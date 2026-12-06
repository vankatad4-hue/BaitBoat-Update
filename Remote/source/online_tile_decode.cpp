#include "online_tile_decode.h"

#include <Arduino.h>
#include <PNGdec.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#include <freertos/task.h>
#include <new>

namespace {

constexpr uint32_t TASK_STACK_BYTES = 8192U;
constexpr uint16_t TILE_WIDTH = 256U;
constexpr uint16_t TILE_HEIGHT = 256U;
constexpr size_t TILE_PIXEL_BYTES = static_cast<size_t>(TILE_WIDTH) * TILE_HEIGHT * sizeof(uint16_t);

struct DecodeJob {
    online_tile_request::TileKey key = {};
    const uint8_t *pngData = nullptr; // Borrowed from cache or HTTP result owner.
    size_t pngSize = 0U;
};

portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
OnlineTileDecodeState decoderState = ONLINE_TILE_DECODE_STOPPED;
DecodeJob queuedJob = {};
OnlineTileDecodeResult completedResult = {};
TaskHandle_t workerTaskHandle = nullptr;

struct DrawTarget {
    uint16_t *pixels;
    PNG *decoder;
    bool invalidRow;
};

// Convert one decoded PNG scanline into its assigned RGB565 output-row segment.
int drawPngRow(PNGDRAW *line)
{
    // Copy one validated-width PNG row into the PSRAM RGB565 tile buffer and
    // flag out-of-range rows so malformed images cannot overrun the allocation.
    if (!line || !line->pUser)
        return 0;
    DrawTarget *target = static_cast<DrawTarget *>(line->pUser);
    if (line->y < 0 || line->y >= TILE_HEIGHT || line->iWidth != TILE_WIDTH) {
        target->invalidRow = true;
        return 0;
    }
    target->decoder->getLineAsRGB565(line,
        target->pixels + static_cast<size_t>(line->y) * TILE_WIDTH,
        PNG_RGB565_LITTLE_ENDIAN, 0U);
    return 1;
}

// Decode queued PNG buffers on the worker task and publish completed RGB565 tiles.
void workerTask(void *)
{
    // Consume a single borrowed PNG job on the dedicated core-0 worker, decode
    // with per-row/PNG CRC checks, and publish pixels through the guarded slot.
    for (;;) {
        DecodeJob job = {};
        portENTER_CRITICAL(&stateMux);
        if (decoderState == ONLINE_TILE_DECODE_QUEUED) {
            job = queuedJob;
            queuedJob = {};
            decoderState = ONLINE_TILE_DECODE_RUNNING;
        }
        portEXIT_CRITICAL(&stateMux);

        if (!job.pngData) {
            vTaskDelay(pdMS_TO_TICKS(20U));
            continue;
        }

        OnlineTileDecodeResult result = {};
        result.key = job.key;
        result.pixels = static_cast<uint16_t *>(heap_caps_malloc(
            TILE_PIXEL_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        PNG *decoder = static_cast<PNG *>(heap_caps_malloc(
            sizeof(PNG), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));

        bool decoded = false;
        if (result.pixels && decoder) {
            new (decoder) PNG();
            DrawTarget target = { result.pixels, decoder, false };
            const int opened = decoder->openRAM(
                const_cast<uint8_t *>(job.pngData), static_cast<int>(job.pngSize), drawPngRow);
            if (opened == PNG_SUCCESS && decoder->getWidth() == TILE_WIDTH &&
                decoder->getHeight() == TILE_HEIGHT && !decoder->isInterlaced()) {
                decoded = decoder->decode(&target, PNG_CHECK_CRC) == PNG_SUCCESS && !target.invalidRow;
            }
            decoder->close();
            decoder->~PNG();
        }
        if (decoder)
            heap_caps_free(decoder);
        if (!decoded && result.pixels) {
            heap_caps_free(result.pixels);
            result.pixels = nullptr;
        }

        portENTER_CRITICAL(&stateMux);
        completedResult = result;
        decoderState = decoded ? ONLINE_TILE_DECODE_COMPLETE : ONLINE_TILE_DECODE_FAILED;
        portEXIT_CRITICAL(&stateMux);
    }
}

} // namespace

// Initialize PNG decoder worker queues and synchronization before accepting map tiles.
bool onlineTileDecode_begin()
{
    // Start the low-priority pinned decoder once; report task-allocation failure
    // so callers can keep online imagery unavailable without blocking the UI.
    if (workerTaskHandle)
        return true;
    const BaseType_t created = xTaskCreatePinnedToCore(
        workerTask, "osm_decode", TASK_STACK_BYTES, nullptr,
        tskIDLE_PRIORITY + 1, &workerTaskHandle, 0);
    if (created != pdPASS) {
        workerTaskHandle = nullptr;
        return false;
    }
    portENTER_CRITICAL(&stateMux);
    decoderState = ONLINE_TILE_DECODE_IDLE;
    portEXIT_CRITICAL(&stateMux);
    return true;
}

// Return the current decoder lifecycle state for the renderer scheduler.
OnlineTileDecodeState onlineTileDecode_state()
{
    // Return a synchronized snapshot of the worker lifecycle state.
    portENTER_CRITICAL(&stateMux);
    const OnlineTileDecodeState state = decoderState;
    portEXIT_CRITICAL(&stateMux);
    return state;
}

// Queue an owned PNG result for bounded asynchronous decode into PSRAM RGB565 pixels.
bool onlineTileDecode_submit(const online_tile_request::TileKey &key,
                             const uint8_t *pngData, size_t pngSize)
{
    // Queue one validated tile job and borrow its compressed buffer until the
    // completed or failed result is transferred back to the caller.
    if (!workerTaskHandle || !pngData || pngSize == 0U || pngSize > 256U * 1024U ||
        !online_tile_request::valid(key))
        return false;
    portENTER_CRITICAL(&stateMux);
    const bool accepted = decoderState == ONLINE_TILE_DECODE_IDLE;
    if (accepted) {
        queuedJob.key = key;
        queuedJob.pngData = pngData;
        queuedJob.pngSize = pngSize;
        decoderState = ONLINE_TILE_DECODE_QUEUED;
    }
    portEXIT_CRITICAL(&stateMux);
    return accepted;
}

// Transfer one completed decode result and its pixel-buffer ownership to the renderer.
bool onlineTileDecode_takeResult(OnlineTileDecodeResult &result)
{
    // Transfer one completed RGB565 allocation to the caller and reserve the
    // decoder slot until releaseResult() completes its cleanup.
    portENTER_CRITICAL(&stateMux);
    const bool ready = !result.ownsResultSlot &&
        (decoderState == ONLINE_TILE_DECODE_COMPLETE || decoderState == ONLINE_TILE_DECODE_FAILED);
    if (ready) {
        result = completedResult;
        result.ownsResultSlot = true;
        completedResult = {};
        decoderState = ONLINE_TILE_DECODE_RESULT_HELD;
    }
    portEXIT_CRITICAL(&stateMux);
    return ready;
}

// Free any result-owned pixel buffer and clear its key/state metadata.
void onlineTileDecode_releaseResult(OnlineTileDecodeResult &result)
{
    // Free caller-owned decoded pixels and return the worker to its idle state.
    const bool ownsSlot = result.ownsResultSlot;
    if (result.pixels)
        heap_caps_free(result.pixels);
    result = {};
    if (ownsSlot) {
        portENTER_CRITICAL(&stateMux);
        if (decoderState == ONLINE_TILE_DECODE_RESULT_HELD)
            decoderState = ONLINE_TILE_DECODE_IDLE;
        portEXIT_CRITICAL(&stateMux);
    }
}


