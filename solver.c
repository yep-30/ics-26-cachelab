/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/*
 * 探测顺序: b -> E -> s -> 写分配 -> 策略. 全程只用一个事实:
 * 块 t*2^(b+q) 在 q>=s 时全落 0 组, q<s 时散到 t mod 2^(s-q) 组.
 * 注意测 s 之前必须先测 E, 因为要用 E+1 个块去造刚好溢出的情形.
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

    /* E: q=9 保证所有块进 0 组, 装到第 E+1 个必溢出(E+1 个块塞不进 E 行,
     * 与替换策略无关), 所以第一个缺失的 L 减 1 就是 E. */
    E = EMAX;
    for (L = 1; L <= EMAX + 1; L++)
        if (fill_then_miss(b, QMAX, L)) {
            E = L - 1;
            break;
        }

    /* s: 固定 L=E+1, 从小到大试 q. q<s 时块散进 >=2 组, 最满的组 <= ceil((E+1)/2)
     * 个装得下 -> 全命中; q>=s 全挤 0 组 -> 必缺失. 第一个缺失的 q 就是 s. */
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

    /* 策略: 装满块 0..E-1 -> 读 0(变"最近用") -> 读 E 逼出一次换出.
     * LRU 换块 1(读 1 缺/读 0 中), FIFO 换块 0(读 1 中/读 0 缺), 二者必居其一.
     * 坑: 必须先探块 1 再探块 0! 反过来在 LRU 下先读 0 会缺, 这次缺失又把 0
     * 装回来换掉别行, 块 1 的结果被污染成 RANDOM. RANDOM 连续 TR 轮装出
     * 确定性答案的概率 <= (15/16)^3000, 忽略不计. */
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
