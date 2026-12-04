/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/*
 * 探测顺序 b -> E -> s -> 写分配 -> 策略. 只用一个事实: 块 t*2^(b+q) 在
 * q>=s 时全落 0 组, q<s 时散到 t mod 2^(s-q) 组. 测 s 前必须先测 E.
 */

#define QMAX 9        /* s 的上限 */
#define EMAX 16       /* E 的上限 */
#define TR   3000     /* 策略重复轮数 */

/* 装 L 个间隔 2^(b+q) 的块再重读一遍, 返回是否有缺失 */
static int fill_then_miss(int b, int q, int L)
{
    unsigned st = 1u << (b + q);
    int t;

    cache_flush();
    for (t = 0; t < L; t++)
        cache_load((uint32_t)((unsigned)t * st));
    for (t = 0; t < L; t++)
        if (!cache_load((uint32_t)((unsigned)t * st)))
            return 1;
    return 0;
}

void solve(void)
{
    int b = 0, s, E, L, q, policy, wa, tr, h0 = 0, h1 = 0;
    unsigned st;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* E: q=9 全进 0 组, 装到 E+1 个必溢出(与策略无关), 首个缺失的 L-1 即 E. */
    E = EMAX;
    for (L = 1; L <= EMAX + 1; L++)
        if (fill_then_miss(b, QMAX, L)) {
            E = L - 1;
            break;
        }

    /* s: 固定 L=E+1 试 q. q<s 块散到 >=2 组装得下 -> 全命中; q>=s 挤一组必缺失. */
    s = QMAX;
    for (q = 1; q <= QMAX; q++)
        if (fill_then_miss(b, q, E + 1)) {
            s = q;
            break;
        }

    /* 写分配: 清空 -> 写 st -> 读 st, 读命中 = 写缺失把块调进来了 */
    st = 1u << 20;
    cache_flush();
    cache_store(st);
    wa = cache_load(st) ? 1 : 0;

    /* 策略: 装满 0..E-1 -> 读 0 -> 读 E 逼出一次换出. LRU 换 1, FIFO 换 0.
     * 坑: 必须先探块 1 再探块 0, 否则 LRU 下读 0 缺失会重装并污染块 1 结果. */
    policy = POLICY_LRU;                 /* E=1 不评策略, 填什么都行 */
    if (E > 1) {
        st = 1u << (b + s);              /* 同组相邻块的地址间隔 */
        for (tr = 0; tr < TR; tr++) {
            int t;

            cache_flush();
            for (t = 0; t < E; t++)
                cache_load((uint32_t)((unsigned)t * st));
            cache_load(0);                               /* refresh block 0 */
            cache_load((uint32_t)((unsigned)E * st));    /* force one eviction */
            if (cache_load(st))                          /* probe block 1 first */
                h1++;
            if (cache_load(0))                           /* then block 0 */
                h0++;
        }
        if (h0 == TR && h1 == 0)
            policy = POLICY_LRU;
        else if (h0 == 0 && h1 == TR)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, wa);
}
