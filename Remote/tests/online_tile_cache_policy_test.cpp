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

    return 0;
}
