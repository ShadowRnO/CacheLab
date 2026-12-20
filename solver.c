#include "solver.h"

/* Replaying every block detects any eviction, even under RANDOM. */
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

static int replacement(int E, uint32_t stride)
{
    if (E == 1)
        return POLICY_LRU;

    int first = -1;
    for (int trial = 0; trial < 64; ++trial) {
        cache_flush();
        for (int i = 0; i < E; ++i)
            cache_load(i * stride);
        cache_load(0);              /* LRU now evicts 1, FIFO still evicts 0. */
        cache_load(E * stride);

        int victim;
        if (!cache_load(0))
            victim = 0;
        else if (!cache_load(stride))
            victim = 1;
        else
            return POLICY_RANDOM;
        if (trial && first != victim)
            return POLICY_RANDOM;
        first = victim;
    }
    return first == 0 ? POLICY_FIFO : POLICY_LRU;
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

    /* At most nine set bits. This stride always targets set zero. */
    int E = 1;
    while (all_fit(E + 1, 1u << (b + 9)))
        ++E;

    /* With fewer than s bits skipped, the blocks span at least two sets. */
    int s = 0;
    while (all_fit(E + 1, 1u << (b + s)))
        ++s;

    int policy = replacement(E, 1u << (b + s));
    report(b, s, E, policy, write_allocate);
}
