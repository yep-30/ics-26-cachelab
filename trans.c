/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 *
 * 落组: A[i][j]=(M*i+j)/8%32, B[j][i]=(N*j+i)/8%32; perf.c 滤掉栈访问, temp 当寄存器.
 * 一个函数内完成, 循环变量外最多 12 个 int(这里 temp[8]+4 个循环变量).
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int ii, jj, r, t, temp[8];

    if (M == 32 && N == 32) {
        /* 32x32: 8x8 分块, 整行缓冲再散射写 B. 290 miss (线 300). */
        for (ii = 0; ii < 32; ii += 8)
            for (jj = 0; jj < 32; jj += 8)
                for (r = ii; r < ii + 8; r++) {
                    for (t = 0; t < 8; t++)
                        temp[t] = A[r][jj + t];
                    for (t = 0; t < 8; t++)
                        B[jj + t][r] = temp[t];
                }
    } else if (M == 64 && N == 64) {
        /* 64x64: A 块沿行对齐, B 块沿列对齐. 一次 4 列, 4 个 B 块组号差 8
         * 不冲突, 跨 8 行驻留后写满; 后 4 列先走热行. 1430 (线 1300). */
        for (ii = 0; ii < 64; ii += 8)
            for (jj = 0; jj < 64; jj += 8) {
                for (r = 0; r < 8; r++) {            /* first 4 cols, rows 0..7 */
                    for (t = 0; t < 4; t++)
                        temp[t] = A[ii + r][jj + t];
                    for (t = 0; t < 4; t++)
                        B[jj + t][ii + r] = temp[t];
                }
                for (r = 4; r < 8; r++) {            /* last 4 cols, rows 4..7 first */
                    for (t = 0; t < 4; t++)
                        temp[t] = A[ii + r][jj + 4 + t];
                    for (t = 0; t < 4; t++)
                        B[jj + 4 + t][ii + r] = temp[t];
                }
                for (r = 0; r < 4; r++) {            /* then rows 0..3 */
                    for (t = 0; t < 4; t++)
                        temp[t] = A[ii + r][jj + 4 + t];
                    for (t = 0; t < 4; t++)
                        B[jj + 4 + t][ii + r] = temp[t];
                }
            }
    } else {
        /* 61x67: 行距奇数, 冲突被打散, 8x8 行缓冲 + 列外层即可.
         * 边界要夹. 1751 (线 2000). */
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

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
