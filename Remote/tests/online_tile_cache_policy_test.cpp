#include "online_tile_cache_policy.h"

#include <assert.h>

using namespace online_tile_cache;

int main()
{
    ResponseDirectives unknownHeaders{};
    assert(freshnessMs(unknownHeaders) == 604800000U);

    ResponseDirectives serverMaxAge{};
    serverMaxAge.hasServerFreshness = true;
    serverMaxAge.serverFreshnessSeconds = 3600U;
    assert(freshnessMs(serverMaxAge) == 3600000U);

    ResponseDirectives immediateValidation{};
    immediateValidation.noCache = true;
    assert(mayPersist(immediateValidation));
    assert(freshnessMs(immediateValidation) == 0U);

    ResponseDirectives noStore{};
    noStore.noStore = true;
    assert(!mayPersist(noStore));
    assert(freshnessMs(noStore) == 0U);

    CachedTile absent{};
    assert(lookupAction(absent, 100U) == LookupAction::FETCH);

    CachedTile fresh{};
    fresh.present = true;
    fresh.freshUntilMs = 200U;
    assert(lookupAction(fresh, 199U) == LookupAction::USE_CACHED);
    assert(lookupAction(fresh, 200U) == LookupAction::REVALIDATE);

    CachedTile wrappingDeadline{};
    wrappingDeadline.present = true;
    wrappingDeadline.freshUntilMs = 25U;
    assert(lookupAction(wrappingDeadline, 0xFFFFFFF0U) == LookupAction::USE_CACHED);
    assert(lookupAction(wrappingDeadline, 25U) == LookupAction::REVALIDATE);

    CachedTile revalidateEveryTime{};
    revalidateEveryTime.present = true;
    revalidateEveryTime.noCache = true;
    revalidateEveryTime.freshUntilMs = 5000U;
    assert(lookupAction(revalidateEveryTime, 1000U) == LookupAction::REVALIDATE);

    CachedTile freshMustRevalidate{};
    freshMustRevalidate.present = true;
    freshMustRevalidate.mustRevalidate = true;
    freshMustRevalidate.freshUntilMs = 5000U;
    assert(lookupAction(freshMustRevalidate, 1000U) == LookupAction::USE_CACHED);
    assert(lookupAction(freshMustRevalidate, 5000U) == LookupAction::REVALIDATE);

    CachedTile forbiddenReuse{};
    forbiddenReuse.present = true;
    forbiddenReuse.noStore = true;
    assert(lookupAction(forbiddenReuse, 1000U) == LookupAction::BYPASS_CACHE);

    CachedTile validators{};
    validators.hasLastModified = true;
    assert(conditionalValidator(validators) == ConditionalValidator::IF_MODIFIED_SINCE);
    validators.hasEntityTag = true;
    assert(conditionalValidator(validators) == ConditionalValidator::IF_NONE_MATCH);
    validators.hasLastModified = false;
    assert(conditionalValidator(validators) == ConditionalValidator::IF_NONE_MATCH);

    ResponseDirectives parsed{};
    assert(parseResponseDirectives("public, Max-Age=60", nullptr, nullptr, nullptr, parsed));
    assert(parsed.hasServerFreshness && parsed.serverFreshnessSeconds == 60U);
    assert(freshnessMs(parsed) == 60000U);

    ResponseDirectives quotedAge{};
    assert(parseResponseDirectives("max-age=\"120\"", nullptr, nullptr, nullptr, quotedAge));
    assert(quotedAge.serverFreshnessSeconds == 120U);

    ResponseDirectives expiry{};
    assert(parseResponseDirectives(nullptr,
        "Sun, 06 Nov 1994 09:49:37 GMT",
        "Sun, 06 Nov 1994 08:49:37 GMT", nullptr, expiry));
    assert(expiry.hasServerFreshness && expiry.serverFreshnessSeconds == 3600U);

    ResponseDirectives expired{};
    assert(parseResponseDirectives(nullptr,
        "Sun, 06 Nov 1994 08:49:37 GMT",
        "Sun, 06 Nov 1994 09:49:37 GMT", nullptr, expired));
    assert(expired.hasServerFreshness && expired.serverFreshnessSeconds == 0U);

    ResponseDirectives cacheRestrictions{};
    assert(parseResponseDirectives("public, NO-STORE, max-age=3600", nullptr, nullptr, nullptr,
                                   cacheRestrictions));
    assert(cacheRestrictions.noStore && !mayPersist(cacheRestrictions));
    assert(freshnessMs(cacheRestrictions) == 0U);

    ResponseDirectives mustRevalidate{};
    assert(parseResponseDirectives("max-age=60, must-revalidate", nullptr, nullptr,
                                   nullptr, mustRevalidate));
    assert(mustRevalidate.mustRevalidate);

    ResponseDirectives badHeaders{};
    assert(!parseResponseDirectives("max-age=invalid", "not an HTTP date", nullptr, nullptr,
                                    badHeaders));
    assert(freshnessMs(badHeaders) == 604800000U);

    ResponseDirectives agedMaxAge{};
    assert(parseResponseDirectives("max-age=60", nullptr, nullptr, "45", agedMaxAge));
    assert(agedMaxAge.serverFreshnessSeconds == 15U);
    assert(freshnessMs(agedMaxAge) == 15000U);

    ResponseDirectives alreadyExpired{};
    assert(parseResponseDirectives("max-age=60", nullptr, nullptr, "90", alreadyExpired));
    assert(alreadyExpired.serverFreshnessSeconds == 0U);

    ResponseDirectives malformedAge{};
    assert(parseResponseDirectives("max-age=60", nullptr, nullptr, "old", malformedAge));
    assert(malformedAge.serverFreshnessSeconds == 0U);

    ResponseDirectives agedExpires{};
    assert(parseResponseDirectives(nullptr,
        "Sun, 06 Nov 1994 09:49:37 GMT",
        "Sun, 06 Nov 1994 08:49:37 GMT", "600", agedExpires));
    assert(agedExpires.serverFreshnessSeconds == 3000U);

    return 0;
}
