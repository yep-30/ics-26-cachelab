/*
 * trans.c - 矩阵转置 B = A^T (Lab4 Part B)
 *
 * 缓存: 32 组 / 直接映射 / 32 字节块(8 个 int)。tracegen 把 A、B 放在同一个
 * 4096 对齐的结构体里(B 偏移 262144), 参数类型 int A[N][M], 行距就是 M / N:
 *   A[i][j] -> (M*i+j)/8 mod 32 组      B[j][i] -> (N*j+i)/8 mod 32 组
 * perf.c 会滤掉栈上的访问, 局部数组 temp 相当于不计费的寄存器。
 * 预算: 循环变量外最多 12 个 int -> 这里只用 temp[8] + 4 个循环变量。
 * 规则要求一个函数完成, 所以三个尺寸的分支全部内联在 transpose_submit 里。
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int ii, jj, r, t, temp[8];

    if (M == 32 && N == 32) {
        /* 32x32: 行距 32, A 一行正好 4 块. 8x8 分块, 整行缓冲进 temp 再
         * 散射写进 8 个 B 行, 每块基本只碰一次. 实测 290 (满分线 300). */
        for (ii = 0; ii < 32; ii += 8)
            for (jj = 0; jj < 32; jj += 8)
                for (r = ii; r < ii + 8; r++) {
                    for (t = 0; t < 8; t++)
                        temp[t] = A[r][jj + t];
                    for (t = 0; t < 8; t++)
                        B[jj + t][r] = temp[t];
                }
    } else if (M == 64 && N == 64) {
        /* 64x64: 行距 64 -> A 组号 = 8*(i%4)+j/8, B 组号 = 8*(j%4)+i/8.
         * A 的块按行对齐(连续 8 个 j 同块), B 的块按列对齐(连续 8 个 i 同块).
         * 一次只处理 4 列: 这 4 个 B 块占 4 个互不冲突的组, 在 8 行之间保持
         * 驻留, 每行写 1 个 int、8 行后恰好写满. 后 4 列先处理 ii+4..ii+7
         * (其 A 块刚读过还在缓存). 实测 1430 (基线 1638, 满分线 1300). */
        for (ii = 0; ii < 64; ii += 8)
            for (jj = 0; jj < 64; jj += 8) {
                for (r = 0; r < 8; r++) {            /* 前 4 列, 行 0..7 */
                    for (t = 0; t < 4; t++)
                        temp[t] = A[ii + r][jj + t];
                    for (t = 0; t < 4; t++)
                        B[jj + t][ii + r] = temp[t];
                }
                for (r = 4; r < 8; r++) {            /* 后 4 列, 先走后 4 行 */
                    for (t = 0; t < 4; t++)
                        temp[t] = A[ii + r][jj + 4 + t];
                    for (t = 0; t < 4; t++)
                        B[jj + 4 + t][ii + r] = temp[t];
                }
                for (r = 0; r < 4; r++) {            /* 再走前 4 行 */
                    for (t = 0; t < 4; t++)
                        temp[t] = A[ii + r][jj + 4 + t];
                    for (t = 0; t < 4; t++)
                        B[jj + 4 + t][ii + r] = temp[t];
                }
            }
    } else {
        /* 61x67: 行距是奇数, 块边界和行对不齐, 冲突自然被打散,
         * 8x8 行缓冲 + 列循环在外就够. 边界要夹(67 不是 8 的倍数).
         * 实测 1751 (满分线 2000). */
        for (jj = 0; jj < M; jj += 8)
            for (ii = 0; ii < N; ii += 8)
                for (r = ii; r < ii + 8 && r < N; r++) {
                    for (t = 0; t < 8 && jj + t < M; t++)
                        temp[t] = A[r][jj + t];
                    for (t = 0; t < 8 && jj + t < M; t++)
                        B[jj + t][r] = temp[t];
                }
    }
}

/* 朴素逐行扫描, 只作对照(1184 / 4724 / 4424 miss), 不参与计分 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++)
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
}

void registerFunctions()
{
    registerTransFunction(transpose_submit, transpose_submit_desc);
    registerTransFunction(trans, trans_desc);
}

/* 校验 B 是否等于 A 的转置 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++)
        for (j = 0; j < M; ++j)
            if (A[i][j] != B[j][i])
                return 0;
    return 1;
}
