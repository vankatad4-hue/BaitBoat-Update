#include "online_tile_client.h"
#include "network_clock.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#include <freertos/task.h>
#include <string.h>

namespace {

constexpr uint32_t TASK_STACK_BYTES = 10240U;
constexpr uint32_t CONNECT_TIMEOUT_MS = 5000U;
constexpr uint16_t STREAM_IDLE_TIMEOUT_MS = 1000U;
constexpr uint32_t TOTAL_REQUEST_TIMEOUT_MS = 12000U;
constexpr size_t STREAM_CHUNK_BYTES = 1024U;

portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
OnlineTileClientState clientState = ONLINE_TILE_STOPPED;
OnlineTileClientRequest queuedRequest = {};
OnlineTileClientResult completedResult = {};
TaskHandle_t workerTaskHandle = nullptr;

// Copy one bounded HTTP validator/header field and terminate it for cache metadata.
bool copyHeader(String value, char *destination, size_t capacity)
{
    // Copy an HTTP header into its fixed protocol field, rejecting truncation
    // so callers never cache or reuse a partial validator as if it were valid.
    if (!destination || capacity == 0U)
        return false;
    const size_t length = value.length();
    if (length >= capacity) {
        destination[0] = '\0';
        return false;
    }
    memcpy(destination, value.c_str(), length + 1U);
    return true;
}

// Accept only a terminated, printable validator value safe to persist and reuse in HTTP headers.
bool isSafeValidator(const char *text, size_t capacity)
{
    // Allow absent validators but reject unterminated or control-character
    // input before it is passed to HTTPClient as a conditional request header.
    if (!text)
        return true;
    size_t length = 0U;
    while (length < capacity && text[length] != '\0') {
        const unsigned char value = static_cast<unsigned char>(text[length]);
        if (value < 0x20U || value == 0x7FU)
            return false; // Prevent request-header injection.
        ++length;
    }
    return length < capacity;
}

// Publish one completed request result under the worker's result lock.
void publish(OnlineTileClientResult &result)
{
    // Atomically hand the completed result and its PSRAM buffer to the UI-side
    // consumer; clear the worker copy to make ownership transfer explicit.
    portENTER_CRITICAL(&stateMux);
    completedResult = result;
    result.pngData = nullptr; // Ownership moved to completedResult.
    clientState = result.error == ONLINE_TILE_ERROR_NONE
        ? ONLINE_TILE_COMPLETE : ONLINE_TILE_FAILED;
    portEXIT_CRITICAL(&stateMux);
}

// Perform the bounded conditional tile HTTP request and validate status, size, PNG and ownership.
OnlineTileClientResult performRequest(const OnlineTileClientRequest &request)
{
    // Perform one bounded HTTPS tile transaction, validating response metadata
    // and the PNG envelope before exposing its allocated body to the renderer.
    OnlineTileClientResult result = {};
    result.request = request;
    const uint32_t startedAt = millis();

    if (WiFi.status() != WL_CONNECTED) {
        result.error = ONLINE_TILE_ERROR_NOT_CONNECTED;
        return result;
    }
    if (!network_clock::valid()) {
        result.error = ONLINE_TILE_ERROR_CLOCK_NOT_SET;
        return result;
    }

    char url[96] = {};
    if (!online_tile_request::buildUrl(request.key, url, sizeof(url))) {
        result.error = ONLINE_TILE_ERROR_TLS_OR_HTTP_BEGIN;
        return result;
    }

    NetworkClientSecure tlsClient;
    tlsClient.useBuiltinCACertBundle();
    tlsClient.setHandshakeTimeout(5U);

    HTTPClient http;
    http.setConnectTimeout(static_cast<int32_t>(CONNECT_TIMEOUT_MS));
    http.setTimeout(STREAM_IDLE_TIMEOUT_MS);
    http.setReuse(false);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    http.setUserAgent(online_tile_request::USER_AGENT);
    http.addHeader("Accept", "image/png");
    http.setAcceptEncoding("identity");
    if (request.etag[0])
        http.addHeader("If-None-Match", request.etag);
    else if (request.lastModified[0])
        http.addHeader("If-Modified-Since", request.lastModified);

    static const char *responseHeaderNames[] = {
        "Content-Type", "Cache-Control", "Expires", "Date", "Age",
        "ETag", "Last-Modified"
    };
    http.collectHeaders(responseHeaderNames,
        sizeof(responseHeaderNames) / sizeof(responseHeaderNames[0]));

    if (!http.begin(tlsClient, url)) {
        result.error = ONLINE_TILE_ERROR_TLS_OR_HTTP_BEGIN;
        return result;
    }

    result.httpStatus = http.GET();
    const bool headersCopied =
        copyHeader(http.header("Content-Type"), result.contentType, sizeof(result.contentType)) &
        copyHeader(http.header("Cache-Control"), result.cacheControl, sizeof(result.cacheControl)) &
        copyHeader(http.header("Expires"), result.expires, sizeof(result.expires)) &
        copyHeader(http.header("Date"), result.serverDate, sizeof(result.serverDate)) &
        copyHeader(http.header("Age"), result.age, sizeof(result.age)) &
        copyHeader(http.header("ETag"), result.responseEtag, sizeof(result.responseEtag)) &
        copyHeader(http.header("Last-Modified"), result.responseLastModified,
                   sizeof(result.responseLastModified));
    result.responseHeadersTruncated = !headersCopied;

    if (result.httpStatus == HTTP_CODE_NOT_MODIFIED) {
        // A 304 has no image body; the future cache owner must restore its tile.
        result.error = ONLINE_TILE_ERROR_NONE;
        http.end();
        result.elapsedMs = millis() - startedAt;
        return result;
    }
    if (result.httpStatus != HTTP_CODE_OK) {
        result.error = ONLINE_TILE_ERROR_HTTP_STATUS;
        http.end();
        result.elapsedMs = millis() - startedAt;
        return result;
    }
    if (strcmp(result.contentType, "image/png") != 0) {
        result.error = ONLINE_TILE_ERROR_CONTENT_TYPE;
        http.end();
        result.elapsedMs = millis() - startedAt;
        return result;
    }

    const int32_t announcedSize = http.getSize();
    // Require Content-Length so the fixed-size reader never mistakes chunked
    // transfer framing or an unfinished stream for a complete PNG file.
    if (announcedSize <= 0) {
        result.error = ONLINE_TILE_ERROR_CONTENT_LENGTH;
        http.end();
        result.elapsedMs = millis() - startedAt;
        return result;
    }
    if (announcedSize > static_cast<int32_t>(ONLINE_TILE_MAX_PNG_BYTES)) {
        result.error = ONLINE_TILE_ERROR_TOO_LARGE;
        http.end();
        result.elapsedMs = millis() - startedAt;
        return result;
    }

    const size_t responseCapacity = static_cast<size_t>(announcedSize);
    result.pngData = static_cast<uint8_t *>(heap_caps_malloc(
        responseCapacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!result.pngData) {
        result.error = ONLINE_TILE_ERROR_NO_MEMORY;
        http.end();
        result.elapsedMs = millis() - startedAt;
        return result;
    }

    NetworkClient *stream = http.getStreamPtr();
    bool complete = false;
    while (stream && result.pngSize < static_cast<uint32_t>(announcedSize) &&
           millis() - startedAt < TOTAL_REQUEST_TIMEOUT_MS) {
        const int available = stream->available();
        if (available > 0) {
            const size_t remaining = responseCapacity - result.pngSize;
            const size_t wanted = (static_cast<size_t>(available) < STREAM_CHUNK_BYTES)
                ? static_cast<size_t>(available) : STREAM_CHUNK_BYTES;
            if (wanted > remaining) {
                result.error = ONLINE_TILE_ERROR_TOO_LARGE;
                break;
            }
            const size_t count = stream->readBytes(result.pngData + result.pngSize, wanted);
            result.pngSize += static_cast<uint32_t>(count);
            if (count != wanted) {
                result.error = ONLINE_TILE_ERROR_BODY_INCOMPLETE;
                break;
            }
            if (result.pngSize == static_cast<uint32_t>(announcedSize)) {
                complete = true;
                break;
            }
        } else if (!stream->connected()) {
            break;
        } else {
            vTaskDelay(pdMS_TO_TICKS(10U));
        }
    }

    if (result.error == ONLINE_TILE_ERROR_NONE && !complete)
        result.error = (millis() - startedAt >= TOTAL_REQUEST_TIMEOUT_MS)
            ? ONLINE_TILE_ERROR_TIMEOUT : ONLINE_TILE_ERROR_BODY_INCOMPLETE;
    if (result.error == ONLINE_TILE_ERROR_NONE) {
        static const uint8_t pngSignature[8] = {
            0x89U, 'P', 'N', 'G', 0x0DU, 0x0AU, 0x1AU, 0x0AU
        };
        if (result.pngSize < sizeof(pngSignature) ||
            memcmp(result.pngData, pngSignature, sizeof(pngSignature)) != 0)
            result.error = ONLINE_TILE_ERROR_PNG_SIGNATURE;
        else if (!online_tile_request::hasTilePngDimensions(result.pngData, result.pngSize))
            result.error = ONLINE_TILE_ERROR_PNG_DIMENSIONS;
    }
    if (result.error != ONLINE_TILE_ERROR_NONE) {
        heap_caps_free(result.pngData);
        result.pngData = nullptr;
        result.pngSize = 0U;
    }
    http.end();
    result.elapsedMs = millis() - startedAt;
    return result;
}

// Drain queued client requests on the network worker, keeping blocking HTTP work off the UI task.
void workerTask(void *)
{
    // Serialize the one-slot request queue on a low-priority task so TLS and
    // streamed response reads never block LVGL, SD access, or radio handling.
    for (;;) {
        OnlineTileClientRequest request = {};
        bool haveRequest = false;
        portENTER_CRITICAL(&stateMux);
        if (clientState == ONLINE_TILE_QUEUED) {
            request = queuedRequest;
            clientState = ONLINE_TILE_FETCHING;
            haveRequest = true;
        }
        portEXIT_CRITICAL(&stateMux);

        if (!haveRequest) {
            vTaskDelay(pdMS_TO_TICKS(20U));
            continue;
        }

        OnlineTileClientResult result = performRequest(request);
        publish(result);
    }
}

} // namespace

// Initialize the asynchronous HTTP client worker and its request/result synchronization state.
bool onlineTileClient_begin()
{
    // Start the online-map worker once; an already-created worker is reusable.
    if (workerTaskHandle)
        return true;
    const BaseType_t created = xTaskCreate(
        workerTask, "osm_tile", TASK_STACK_BYTES, nullptr,
        tskIDLE_PRIORITY + 1, &workerTaskHandle);
    if (created != pdPASS) {
        workerTaskHandle = nullptr;
        return false;
    }
    portENTER_CRITICAL(&stateMux);
    clientState = ONLINE_TILE_IDLE;
    portEXIT_CRITICAL(&stateMux);
    return true;
}

// Return the current request-worker lifecycle state.
OnlineTileClientState onlineTileClient_state()
{
    // Return a consistent snapshot of the worker state without exposing its
    // shared queue/result storage to the UI task.
    portENTER_CRITICAL(&stateMux);
    const OnlineTileClientState state = clientState;
    portEXIT_CRITICAL(&stateMux);
    return state;
}

// Queue one validated tile request unless the client is stopped or another request is active.
bool onlineTileClient_submit(const OnlineTileClientRequest &request)
{
    // Accept exactly one validated XYZ request only while the previous result
    // has been released, keeping network work and PSRAM use strictly bounded.
    if (!workerTaskHandle || !online_tile_request::valid(request.key) ||
        !isSafeValidator(request.etag, sizeof(request.etag)) ||
        !isSafeValidator(request.lastModified, sizeof(request.lastModified)))
        return false;

    portENTER_CRITICAL(&stateMux);
    const bool accepted = clientState == ONLINE_TILE_IDLE;
    if (accepted) {
        queuedRequest = request;
        clientState = ONLINE_TILE_QUEUED;
    }
    portEXIT_CRITICAL(&stateMux);
    return accepted;
}

// Move a published HTTP result to the caller, transferring any owned response buffer.
bool onlineTileClient_takeResult(OnlineTileClientResult &result)
{
    // Move one finished response into caller ownership and hold the request
    // slot until releaseResult() completes its buffer cleanup.
    portENTER_CRITICAL(&stateMux);
    const bool ready = !result.ownsClientSlot &&
        (clientState == ONLINE_TILE_COMPLETE || clientState == ONLINE_TILE_FAILED);
    if (ready) {
        result = completedResult;
        result.ownsClientSlot = true;
        completedResult = {};
        clientState = ONLINE_TILE_RESULT_HELD;
    }
    portEXIT_CRITICAL(&stateMux);
    return ready;
}

// Free any result-owned PNG buffer and clear the caller's result object.
void onlineTileClient_releaseResult(OnlineTileClientResult &result)
{
    // Free caller-owned response memory and reopen the single-request slot.
    const bool ownedClientSlot = result.ownsClientSlot;
    if (result.pngData)
        heap_caps_free(result.pngData);
    result = {};
    if (ownedClientSlot) {
        portENTER_CRITICAL(&stateMux);
        if (clientState == ONLINE_TILE_RESULT_HELD)
            clientState = ONLINE_TILE_IDLE;
        portEXIT_CRITICAL(&stateMux);
    }
}
