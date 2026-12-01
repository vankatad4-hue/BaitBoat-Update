#pragma once

#include <stdint.h>

// Pure policy helpers used by the online tile cache and renderer. These
// functions do not fetch or persist tiles; the adapter passes response-header
// values to the parser below and applies the resulting policy to storage and
// conditional requests.
namespace online_tile_cache {

// OSM's standard tile policy requires at least seven days when the response
// freshness headers cannot be interpreted by the client.
static constexpr uint32_t FALLBACK_FRESHNESS_SECONDS = 7U * 24U * 60U * 60U;
static constexpr uint32_t MAX_WRAP_SAFE_FRESHNESS_MS = 0x7FFFFFFFU;

struct ResponseDirectives {
    bool noStore = false;
    bool noCache = false;
    bool mustRevalidate = false;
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

namespace detail {

inline bool isSpace(char value)
{
    return value == ' ' || value == '\t' || value == '\r' || value == '\n';
}

inline char lowerAscii(char value)
{
    return value >= 'A' && value <= 'Z'
        ? static_cast<char>(value - 'A' + 'a')
        : value;
}

inline bool equalsAscii(const char *begin, const char *end, const char *expected)
{
    while (begin < end && *expected) {
        if (lowerAscii(*begin++) != *expected++)
            return false;
    }
    return begin == end && *expected == '\0';
}

inline bool parseDeltaSeconds(const char *begin, const char *end, uint32_t &seconds)
{
    while (begin < end && isSpace(*begin)) ++begin;
    while (begin < end && isSpace(end[-1])) --end;
    if (begin < end && *begin == '"') {
        ++begin;
        if (begin == end || end[-1] != '"') return false;
        --end;
    }
    if (begin == end) return false;

    uint32_t value = 0U;
    for (const char *cursor = begin; cursor < end; ++cursor) {
        if (*cursor < '0' || *cursor > '9') return false;
        const uint8_t digit = static_cast<uint8_t>(*cursor - '0');
        if (value > (UINT32_MAX - digit) / 10U) return false;
        value = value * 10U + digit;
    }
    seconds = value;
    return true;
}

inline bool parseAgeSeconds(const char *text, uint32_t &seconds)
{
    if (!text) return false;
    const char *begin = text;
    const char *end = text;
    while (*end) ++end;
    return parseDeltaSeconds(begin, end, seconds);
}

inline bool parseTwoDigits(const char *&cursor, unsigned &value)
{
    if (!cursor[0] || cursor[0] < '0' || cursor[0] > '9' ||
        cursor[1] < '0' || cursor[1] > '9') return false;
    value = static_cast<unsigned>((cursor[0] - '0') * 10 + (cursor[1] - '0'));
    cursor += 2;
    return true;
}

inline bool parseHttpDate(const char *text, int64_t &epochSeconds)
{
    if (!text) return false;
    const char *cursor = text;
    while (*cursor && *cursor != ',') ++cursor;
    if (*cursor != ',') return false;
    ++cursor;
    while (isSpace(*cursor)) ++cursor;

    unsigned day = 0U;
    if (cursor[0] >= '0' && cursor[0] <= '9' &&
        cursor[1] >= '0' && cursor[1] <= '9') {
        day = static_cast<unsigned>((cursor[0] - '0') * 10 + (cursor[1] - '0'));
        cursor += 2;
    } else if (cursor[0] >= '0' && cursor[0] <= '9') {
        day = static_cast<unsigned>(cursor[0] - '0');
        ++cursor;
    } else {
        return false;
    }
    if (*cursor++ != ' ') return false;

    static constexpr const char *MONTHS[12] = {
        "jan", "feb", "mar", "apr", "may", "jun",
        "jul", "aug", "sep", "oct", "nov", "dec"
    };
    if (!cursor[0] || !cursor[1] || !cursor[2]) return false;
    int month = 0;
    for (int i = 0; i < 12; ++i) {
        if (lowerAscii(cursor[0]) == MONTHS[i][0] &&
            lowerAscii(cursor[1]) == MONTHS[i][1] &&
            lowerAscii(cursor[2]) == MONTHS[i][2]) {
            month = i + 1;
            break;
        }
    }
    if (month == 0) return false;
    cursor += 3;
    if (*cursor != ' ') return false;
    ++cursor;

    unsigned year = 0U;
    for (uint8_t i = 0U; i < 4U; ++i) {
        if (!cursor[i] || cursor[i] < '0' || cursor[i] > '9') return false;
        year = year * 10U + static_cast<unsigned>(cursor[i] - '0');
    }
    cursor += 4;
    if (*cursor != ' ') return false;
    ++cursor;

    unsigned hour = 0U, minute = 0U, second = 0U;
    if (!parseTwoDigits(cursor, hour) || *cursor != ':') return false;
    ++cursor;
    if (!parseTwoDigits(cursor, minute) || *cursor != ':') return false;
    ++cursor;
    if (!parseTwoDigits(cursor, second) || *cursor != ' ') return false;
    ++cursor;
    if (!cursor[0] || !cursor[1] || !cursor[2] ||
        !equalsAscii(cursor, cursor + 3, "gmt")) return false;
    cursor += 3;
    while (isSpace(*cursor)) ++cursor;
    if (*cursor != '\0' || year < 1970U || day == 0U ||
        hour > 23U || minute > 59U || second > 59U) return false;

    static constexpr uint8_t MONTH_DAYS[12] = {
        31U, 28U, 31U, 30U, 31U, 30U,
        31U, 31U, 30U, 31U, 30U, 31U
    };
    const bool leapYear = (year % 4U == 0U && year % 100U != 0U) || year % 400U == 0U;
    const uint8_t daysThisMonth = static_cast<uint8_t>(
        MONTH_DAYS[month - 1] + ((month == 2 && leapYear) ? 1U : 0U));
    if (day > daysThisMonth) return false;

    // Convert the Gregorian date to days from 1970-01-01 without libc time APIs.
    int adjustedYear = static_cast<int>(year);
    adjustedYear -= month <= 2 ? 1 : 0;
    const int era = (adjustedYear >= 0 ? adjustedYear : adjustedYear - 399) / 400;
    const unsigned yearOfEra = static_cast<unsigned>(adjustedYear - era * 400);
    const int adjustedMonth = static_cast<int>(month) + (month > 2 ? -3 : 9);
    const unsigned dayOfYear = static_cast<unsigned>((153 * adjustedMonth + 2) / 5) + day - 1U;
    const unsigned dayOfEra = yearOfEra * 365U + yearOfEra / 4U - yearOfEra / 100U + dayOfYear;
    const int64_t daysSinceEpoch = static_cast<int64_t>(era) * 146097 +
        static_cast<int64_t>(dayOfEra) - 719468;
    epochSeconds = daysSinceEpoch * 86400 + hour * 3600U + minute * 60U + second;
    return true;
}

inline void parseCacheControl(const char *text, ResponseDirectives &directives)
{
    if (!text) return;
    const char *cursor = text;
    while (*cursor) {
        while (isSpace(*cursor) || *cursor == ',') ++cursor;
        if (!*cursor) break;

        const char *nameBegin = cursor;
        while (*cursor && *cursor != '=' && *cursor != ',') ++cursor;
        const char *nameEnd = cursor;
        while (nameEnd > nameBegin && isSpace(nameEnd[-1])) --nameEnd;

        const char *valueBegin = cursor;
        const char *valueEnd = cursor;
        if (*cursor == '=') {
            ++cursor;
            valueBegin = cursor;
            bool quoted = false;
            while (*cursor) {
                if (*cursor == '"') quoted = !quoted;
                if (*cursor == ',' && !quoted) break;
                ++cursor;
            }
            valueEnd = cursor;
        }

        if (equalsAscii(nameBegin, nameEnd, "no-store")) {
            directives.noStore = true;
        } else if (equalsAscii(nameBegin, nameEnd, "no-cache")) {
            directives.noCache = true;
        } else if (equalsAscii(nameBegin, nameEnd, "must-revalidate")) {
            directives.mustRevalidate = true;
        } else if (equalsAscii(nameBegin, nameEnd, "max-age")) {
            uint32_t seconds = 0U;
            if (valueBegin != valueEnd && parseDeltaSeconds(valueBegin, valueEnd, seconds)) {
                directives.hasServerFreshness = true;
                directives.serverFreshnessSeconds = seconds;
            }
        }

        if (*cursor == ',') ++cursor;
    }
}

} // namespace detail

// Parse the cache directives most relevant to a private tile cache. Expires is
// converted relative to the response Date header, then the server-reported Age
// is subtracted so the client does not restart the freshness clock at receipt.
// Unsupported/malformed dates leave the seven-day fallback available to
// freshnessMs().
inline bool parseResponseDirectives(const char *cacheControl,
                                    const char *expires,
                                    const char *serverDate,
                                    const char *age,
                                    ResponseDirectives &out)
{
    ResponseDirectives parsed{};
    detail::parseCacheControl(cacheControl, parsed);

    if (!parsed.hasServerFreshness) {
        int64_t expiresSeconds = 0;
        int64_t dateSeconds = 0;
        if (detail::parseHttpDate(expires, expiresSeconds) &&
            detail::parseHttpDate(serverDate, dateSeconds)) {
            const int64_t remaining = expiresSeconds - dateSeconds;
            parsed.hasServerFreshness = true;
            parsed.serverFreshnessSeconds = remaining > UINT32_MAX
                ? UINT32_MAX
                : remaining > 0 ? static_cast<uint32_t>(remaining) : 0U;
        }
    }

    if (parsed.hasServerFreshness && age && *age) {
        uint32_t ageSeconds = 0U;
        if (!detail::parseAgeSeconds(age, ageSeconds)) {
            // A supplied but unreadable Age value must not restart the cache
            // lifetime from max-age or Expires alone.
            parsed.serverFreshnessSeconds = 0U;
        } else {
            parsed.serverFreshnessSeconds = ageSeconds >= parsed.serverFreshnessSeconds
                ? 0U
                : parsed.serverFreshnessSeconds - ageSeconds;
        }
    }

    out = parsed;
    return parsed.noStore || parsed.noCache || parsed.mustRevalidate || parsed.hasServerFreshness;
}

// `no-cache` may be stored for revalidation; `no-store` may not be persisted.
inline bool mayPersist(const ResponseDirectives &directives)
{
    return !directives.noStore;
}

// Returns a bounded freshness interval. Missing or unsupported server
// freshness uses the OSM seven-day fallback.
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

// Cache-Control no-store forbids reuse and persistence. no-cache requires a
// validation request before every cached display. must-revalidate metadata is
// retained so the adapter can forbid stale fallback if validation fails; a
// fresh tile may still be used without a request.
inline LookupAction lookupAction(const CachedTile &tile, uint32_t nowMs)
{
    if (!tile.present)
        return LookupAction::FETCH;
    if (tile.noStore)
        return LookupAction::BYPASS_CACHE;
    // Intervals are capped below half the uint32_t clock range, so this
    // subtraction distinguishes a reached deadline across millis() rollover.
    const bool expired = static_cast<uint32_t>(nowMs - tile.freshUntilMs) < 0x80000000U;
    if (tile.noCache || expired)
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

