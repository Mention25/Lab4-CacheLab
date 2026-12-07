/* Detect the parameters of one cache using only its public probe API. */
#include "solver.h"

/* The second pass hits throughout exactly when all blocks fit. If one
 * was evicted, the first read of an absent block exposes that eviction. */
static int all_fit(int count, uint32_t stride)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load(i * stride);
    for (int i = 0; i < count; ++i)
        if (!cache_load(i * stride))
            return 0;
    return 1;
}

static int replacement_policy(int ways, uint32_t stride)
{
    if (ways == 1)
        return POLICY_LRU;

    int could_be_fifo = 1;
    int could_be_lru = 1;
    for (int trial = 0; trial < 64; ++trial) {
        cache_flush();
        for (int i = 0; i < ways; ++i)
            cache_load(i * stride);
        cache_load(0);               /* FIFO's oldest is 0, LRU's is now 1. */
        cache_load(ways * stride);   /* Force exactly one eviction. */

        if (!cache_load(0)) {
            could_be_lru = 0;
        } else {
            could_be_fifo = 0;
            if (cache_load(stride))
                could_be_lru = 0;   /* Both survived: a third line was evicted. */
        }
        if (!could_be_fifo && !could_be_lru)
            return POLICY_RANDOM;
    }
    /* RANDOM can imitate one fixed victim for 64 consecutive evictions
     * with probability (1 / ways)^64 for each candidate policy. */
    return could_be_fifo ? POLICY_FIFO : POLICY_LRU;
}

void solve(void)
{
    int b = 0;
    cache_flush();
    cache_load(0);
    while (cache_load(1u << b))
        ++b;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);

    /* With at most nine set index bits, this spacing always hits one set. */
    uint32_t same_set_stride = 1u << (b + 9);
    int ways = 1;
    while (all_fit(ways + 1, same_set_stride))
        ++ways;

    /* At smaller strides the ways + 1 blocks spread across at least two
     * sets. The first stride that makes them overflow is one set period. */
    int s = 0;
    while (all_fit(ways + 1, 1u << (b + s)))
        ++s;

    int policy = replacement_policy(ways, same_set_stride);
    report(b, s, ways, policy, write_allocate);
}
