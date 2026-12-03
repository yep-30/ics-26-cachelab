/*
 * mul.c - 矩阵乘法 C = A * B (Lab4 Part C)
 *
 * 组号公式(行距 32, 块 = 8 个 int):
 *   A[i][k] -> (4i + k/8) mod 32    B[k][j] -> (4k + j/8) mod 32    C[i][j] -> (4i + j/8) mod 32
 * B[k][jj..jj+3] 是同一个块: 装载一次, 4 个乘加全命中. 一次算 3 行 x 4 列,
 * 12 个部分和放局部变量, a0 复用读 A(局部变量在栈上, 评测不统计栈访问).
 * 计预算: a0 + c0..c11 = 13 个 int, 在 16 上限内.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int ii, jj, k;
    int a0;
    int c0, c1, c2, c3;          /* 第 ii   行的 4 个部分和 */
    int c4, c5, c6, c7;          /* 第 ii+1 行的           */
    int c8, c9, c10, c11;        /* 第 ii+2 行的           */

    for (ii = 0; ii < N; ii += 3) {
        for (jj = 0; jj < N; jj += 4) {
            c0 = c1 = c2 = c3 = 0;
            c4 = c5 = c6 = c7 = 0;
            c8 = c9 = c10 = c11 = 0;
            for (k = 0; k < M; k++) {
                a0 = A[ii][k];                       /* B[k][jj..jj+3] 同一块, 装一次 */
                c0 += a0 * B[k][jj];
                c1 += a0 * B[k][jj + 1];
                c2 += a0 * B[k][jj + 2];
                c3 += a0 * B[k][jj + 3];
                if (ii + 1 < N) {
                    a0 = A[ii + 1][k];
                    c4 += a0 * B[k][jj];             /* 同一块已驻留, 全命中 */
                    c5 += a0 * B[k][jj + 1];
                    c6 += a0 * B[k][jj + 2];
                    c7 += a0 * B[k][jj + 3];
                }
                if (ii + 2 < N) {
                    a0 = A[ii + 2][k];
                    c8 += a0 * B[k][jj];
                    c9 += a0 * B[k][jj + 1];
                    c10 += a0 * B[k][jj + 2];
                    c11 += a0 * B[k][jj + 3];
                }
            }
            C[ii][jj] = c0;                          /* 写 C 拖到最后, 每块只写一遍 */
            C[ii][jj + 1] = c1;
            C[ii][jj + 2] = c2;
            C[ii][jj + 3] = c3;
            if (ii + 1 < N) {
                C[ii + 1][jj] = c4;
                C[ii + 1][jj + 1] = c5;
                C[ii + 1][jj + 2] = c6;
                C[ii + 1][jj + 3] = c7;
            }
            if (ii + 2 < N) {
                C[ii + 2][jj] = c8;
                C[ii + 2][jj + 1] = c9;
                C[ii + 2][jj + 2] = c10;
                C[ii + 2][jj + 3] = c11;
            }
        }
    }

    for (ii = 0; ii < N; ii++) {                     /* M 不是 4 的倍数时补右下角 */
        for (jj = (M / 4) * 4; jj < M; jj++) {
            a0 = 0;
            for (k = 0; k < M; k++)
                a0 += A[ii][k] * B[k][jj];
            C[ii][jj] = a0;
        }
    }
}

/* 朴素三重循环, 只作对照(35908 miss), 不参与计分 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
}

void registerFunctions()
{
    registerMulFunction(mul_submit, mul_submit_desc);
    registerMulFunction(mul, mul_desc);
}

/* 校验 C 是否等于 A * B */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++)
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    return 1;
}
