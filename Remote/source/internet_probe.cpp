#include "internet_probe.h"
#include "network_clock.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#include <freertos/task.h>

namespace {

// Google documents this 204 endpoint for network connectivity checks. A captive
// portal or a failed TLS/HTTP exchange must not be reported as reachable.
constexpr char PROBE_URL[] = "https://connectivitycheck.gstatic.com/generate_204";
constexpr uint32_t PROBE_INTERVAL_MS = 30000U;
constexpr int32_t PROBE_TIMEOUT_MS = 5000;
constexpr uint32_t PROBE_HANDSHAKE_TIMEOUT_SECONDS = 5U;
constexpr uint32_t PROBE_TASK_STACK_BYTES = 10240U;

portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
InternetProbeState probeState = INTERNET_PROBE_UNKNOWN;
TaskHandle_t probeTaskHandle = nullptr;

// Publish a probe result atomically for display/map-source readers.
void publishState(InternetProbeState state)
{
    portENTER_CRITICAL(&stateMux);
    probeState = state;
    portEXIT_CRITICAL(&stateMux);
}

// Run periodic DNS/TLS/HTTP checks away from control and LVGL callbacks.
void internetProbeTask(void *parameter)
{
    (void)parameter;
    for (;;) {
        if (WiFi.status() != WL_CONNECTED) {
            publishState(INTERNET_PROBE_UNKNOWN);
        } else if (!network_clock::valid()) {
            // Wait for authenticated Boat GPS UTC before checking TLS peers.
            publishState(INTERNET_PROBE_UNKNOWN);
        } else {
            NetworkClientSecure tlsClient;
            tlsClient.useBuiltinCACertBundle();
            tlsClient.setHandshakeTimeout(PROBE_HANDSHAKE_TIMEOUT_SECONDS);

            HTTPClient http;
            http.setConnectTimeout(PROBE_TIMEOUT_MS);
            http.setTimeout(PROBE_TIMEOUT_MS);
            http.setReuse(false);

            bool reachable = false;
            if (http.begin(tlsClient, PROBE_URL)) {
                // The endpoint returns 204 without a response body. Other status
                // codes, redirects, captive portals and TLS failures are not OK.
                reachable = (http.GET() == HTTP_CODE_NO_CONTENT);
                http.end();
            }
            publishState(reachable ? INTERNET_PROBE_REACHABLE : INTERNET_PROBE_UNREACHABLE);
        }

        vTaskDelay(pdMS_TO_TICKS(PROBE_INTERVAL_MS));
    }
}

} // namespace

// Start the low-priority reachability worker once; return whether creation succeeded.
bool internetProbe_begin()
{
    if (probeTaskHandle != nullptr)
        return true;

    const BaseType_t created = xTaskCreate(
        internetProbeTask,
        "internet_probe",
        PROBE_TASK_STACK_BYTES,
        nullptr,
        tskIDLE_PRIORITY + 1, // Low priority; network-stack tasks remain higher priority.
        &probeTaskHandle);
    return created == pdPASS;
}

// Return a critical-section-protected snapshot of the latest connectivity result.
InternetProbeState internetProbe_getState()
{
    portENTER_CRITICAL(&stateMux);
    const InternetProbeState snapshot = probeState;
    portEXIT_CRITICAL(&stateMux);
    return snapshot;
}

// Invalidate the current result after a Wi-Fi transition so ONLINE waits for recheck.
void internetProbe_reset()
{
    publishState(INTERNET_PROBE_UNKNOWN);
}
