/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 *
 * 组号公式(行距 32, 块 = 8 个 int):
 *   A[i][k] -> (4i + k/8) mod 32    B[k][j] -> (4k + j/8) mod 32    C[i][j] -> (4i + j/8) mod 32
 * B[k][jj..jj+3] 是同一个块: 装载一次, 3 行 x 4 列 = 12 次乘加全用它.
 * 一次算 3 行 x 4 列, 12 个部分和放局部变量, a0 中转读 A(-O0 下不内联读,
 * 否则 A 块和 B 块同组会互挤). 计预算: a0 + c0..c11 = 13 个 int, 在 16 内.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int ii, jj, k;
    int a0;
    int c0, c1, c2, c3;          /* row ii   partial sums */
    int c4, c5, c6, c7;          /* row ii+1 partial sums */
    int c8, c9, c10, c11;        /* row ii+2 partial sums */

    for (ii = 0; ii < N; ii += 3) {
        for (jj = 0; jj < N; jj += 4) {
            c0 = c1 = c2 = c3 = 0;
            c4 = c5 = c6 = c7 = 0;
            c8 = c9 = c10 = c11 = 0;
            for (k = 0; k < M; k++) {
                a0 = A[ii][k];                       /* B[k][jj..jj+3] one block, loaded once */
                c0 += a0 * B[k][jj];
                c1 += a0 * B[k][jj + 1];
                c2 += a0 * B[k][jj + 2];
                c3 += a0 * B[k][jj + 3];
                if (ii + 1 < N) {
                    a0 = A[ii + 1][k];
                    c4 += a0 * B[k][jj];             /* same block still resident */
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
            C[ii][jj] = c0;                          /* write C at the end, one pass per block */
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

    for (ii = 0; ii < N; ii++) {                     /* leftover cols if N not multiple of 4 */
        for (jj = (N / 4) * 4; jj < N; jj++) {
            a0 = 0;
            for (k = 0; k < M; k++)
                a0 += A[ii][k] * B[k][jj];
            C[ii][jj] = a0;
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
