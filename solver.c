/*
 * solver.c - 缓存逆向 (Lab4 Bonus)
 *
 * 只能靠 cache_load/store 的命中与否猜出 b, s, E, policy, write_allocate.
 * 全程只用一个事实: 块 t*2^(b+q) 在 q>=s 时全落 0 组, q<s 时散到 t mod 2^(s-q) 组.
 * 顺序: b -> E -> s -> 写分配 -> 策略(测 s 之前必须先测 E, 因为要用 E+1 造溢出).
 */
#include "solver.h"

#define QMAX 9        /* s 的上限 */
#define EMAX 16       /* E 的上限 */
#define TR   3000     /* 策略重复轮数 */

/* 装 L 个间隔 2^(b+q) 的块再重读, 返回是否有缺失 */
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
    int b, s, E, L, q, policy, wa, tr, h0 = 0, h1 = 0;
    unsigned st;

    /* b: 读 0 装块 0, 依次试 1<<k. k<b 还在块 0 内(命中),
     * k=b 到了块 1 且 s>=1 保证不同组 -> 必缺失, 第一个缺失的 k 即 b. */
    cache_flush();
    cache_load(0);
    b = 0;
    while (b < 31 && cache_load(1u << b))
        b++;

    /* E: q=9 保证所有块进 0 组, 装到 E+1 个必溢出(E+1 个块塞不进 E 行,
     * 与替换策略无关), 所以第一个缺失的 L 减 1 就是 E. */
    E = EMAX;
    for (L = 1; L <= EMAX + 1; L++)
        if (fill_then_miss(b, QMAX, L)) {
            E = L - 1;
            break;
        }

    /* s: 固定 L=E+1. q<s 时块散进 >=2 组, 最满的组 <= ceil((E+1)/2) 个装得下
     * -> 全命中; q>=s 全挤一组 -> 必缺失. 第一个缺失的 q 就是 s. */
    s = QMAX;
    for (q = 1; q <= QMAX; q++)
        if (fill_then_miss(b, q, E + 1)) {
            s = q;
            break;
        }

    /* 写分配: 清空 -> 写 X -> 读 X, 读命中 = 写缺失把块调进来了 */
    st = 1u << 20;
    cache_flush();
    cache_store(st);
    wa = cache_load(st) ? 1 : 0;

    /* 策略: 装满块 0..E-1 -> 读 0(变"最近用") -> 读 E 逼出一次换出.
     * LRU 换 1(读1缺/读0中), FIFO 换 0(读1中/读0缺), 二者必居其一.
     * 坑: 必须先探块 1 再探块 0! 反过来在 LRU 下先读 0 会缺, 这次缺失
     * 又把 0 装回来换掉别的行, 块 1 的结果就被污染成 RANDOM 了.
     * RANDOM 连续 TR 轮都装作确定性策略的概率 <= (15/16)^3000, 忽略不计. */
    policy = POLICY_LRU;                 /* E=1 不评策略, 填什么都行 */
    if (E > 1) {
        st = 1u << (b + s);              /* 同组相邻块的地址间隔 */
        for (tr = 0; tr < TR; tr++) {
            int t;

            cache_flush();
            for (t = 0; t < E; t++)
                cache_load((uint32_t)((unsigned)t * st));
            cache_load(0);                               /* 刷新块 0 */
            cache_load((uint32_t)((unsigned)E * st));    /* 逼出一次换出 */
            if (cache_load(st))                          /* 先探块 1 */
                h1++;
            if (cache_load(0))                           /* 再探块 0 */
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
