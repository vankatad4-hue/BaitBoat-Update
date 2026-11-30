#pragma once

#include <stdint.h>

// Pure policy helpers for a future online tile client. These functions do not
// fetch or persist tiles; the network/cache adapter must supply parsed headers.
namespace online_tile_cache {

// OSM's standard tile policy requires at least seven days when the response
// freshness headers cannot be interpreted by the client.
static constexpr uint32_t FALLBACK_FRESHNESS_SECONDS = 7U * 24U * 60U * 60U;
static constexpr uint32_t MAX_WRAP_SAFE_FRESHNESS_MS = 0x7FFFFFFFU;

struct ResponseDirectives {
    bool noStore = false;
    bool noCache = false;
    bool hasServerFreshness = false; // Cache-Control max-age or parsed Expires.
    uint32_t serverFreshnessSeconds = 0U;
};

struct CachedTile {
    bool present = false;
    bool noStore = false;
    bool mustRevalidate = false;
    bool noCache = false;
    bool hasEntityTag = false;
    bool hasLastModified = false;
    uint32_t freshUntilMs = 0U;
};

enum class LookupAction : uint8_t {
    FETCH,
    USE_CACHED,
    REVALIDATE,
    BYPASS_CACHE
};

enum class ConditionalValidator : uint8_t {
    NONE,
    IF_NONE_MATCH,
    IF_MODIFIED_SINCE
};

// `no-cache` may be stored for revalidation; `no-store` may not be persisted.
inline bool mayPersist(const ResponseDirectives &directives)
{
    return !directives.noStore;
}

// Returns a bounded freshness interval. The caller parses Cache-Control and
// Expires; unrecognized or missing headers use the OSM seven-day fallback.
inline uint32_t freshnessMs(const ResponseDirectives &directives)
{
    if (directives.noStore || directives.noCache)
        return 0U;

    const uint32_t seconds = directives.hasServerFreshness
        ? directives.serverFreshnessSeconds
        : FALLBACK_FRESHNESS_SECONDS;
    const uint64_t milliseconds = static_cast<uint64_t>(seconds) * 1000U;
    return milliseconds > MAX_WRAP_SAFE_FRESHNESS_MS
        ? MAX_WRAP_SAFE_FRESHNESS_MS
        : static_cast<uint32_t>(milliseconds);
}

// Cache-Control no-store forbids reuse and persistence. no-cache and
// must-revalidate require a validation request before any cached display.
inline LookupAction lookupAction(const CachedTile &tile, uint32_t nowMs)
{
    if (!tile.present)
        return LookupAction::FETCH;
    if (tile.noStore)
        return LookupAction::BYPASS_CACHE;
    // Intervals are capped below half the uint32_t clock range, so this
    // subtraction distinguishes a reached deadline across millis() rollover.
    const bool expired = static_cast<uint32_t>(nowMs - tile.freshUntilMs) < 0x80000000U;
    if (tile.noCache || tile.mustRevalidate || expired)
        return LookupAction::REVALIDATE;
    return LookupAction::USE_CACHED;
}

// Prefer the stronger entity tag validator when both validators are present.
inline ConditionalValidator conditionalValidator(const CachedTile &tile)
{
    if (tile.hasEntityTag)
        return ConditionalValidator::IF_NONE_MATCH;
    if (tile.hasLastModified)
        return ConditionalValidator::IF_MODIFIED_SINCE;
    return ConditionalValidator::NONE;
}

} // namespace online_tile_cache
