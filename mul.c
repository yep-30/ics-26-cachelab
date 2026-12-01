/*
 * mul.c - Matrix multiply C = A * B (Lab4 Part C)
 *
 * Cache: 32 sets, direct mapped, 32-byte blocks. tracegen-mul keeps A, B and
 * C in one 4096-aligned struct (B at +262144, C at +524288 bytes), and the
 * functions see int A[N][M] / int B[M][N] / int C[N][N], so for 32x32:
 *   A[i][k] -> set (k/8) mod 32
 *   B[k][j] -> set (j/8) mod 32
 *   C[i][j] -> set (j/8) mod 32
 * The row index cancels out: only four set groups (j/8 = 0..3) are ever
 * touched, and B and C share them. So 8 of the 32 lines hold all B blocks
 * and C blocks of a column band, which is why plain loop reordering cannot
 * help much and a register accumulator is needed.
 *
 * Strategy: for each output row i and each 8-column band jj, keep the eight
 * partial sums c0..c7 in registers and stream k. One B row block (8 ints, one
 * 32-byte block) is loaded once per k and used for all 8 outputs of the band,
 * which is the maximum possible reuse; A[i][k] is one int reused 8 times.
 * Measured 4660 misses.
 *
 * Counted int locals: a0, c0..c7 = 9 (ii, jj, k are loop counters), well
 * inside the 16-int budget. The function is self-contained: no helper calls,
 * no recursion, no globals, no malloc, and A and B are only read.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int ii, jj, k, a0;
    int c0, c1, c2, c3, c4, c5, c6, c7;

    for (ii = 0; ii < N; ii++) {
        for (jj = 0; jj < N; jj += 8) {
            c0 = 0; c1 = 0; c2 = 0; c3 = 0;
            c4 = 0; c5 = 0; c6 = 0; c7 = 0;
            for (k = 0; k < M; k++) {
                a0 = A[ii][k];
                c0 += a0 * B[k][jj];
                c1 += a0 * B[k][jj + 1];
                c2 += a0 * B[k][jj + 2];
                c3 += a0 * B[k][jj + 3];
                c4 += a0 * B[k][jj + 4];
                c5 += a0 * B[k][jj + 5];
                c6 += a0 * B[k][jj + 6];
                c7 += a0 * B[k][jj + 7];
            }
            C[ii][jj] = c0;
            C[ii][jj + 1] = c1;
            C[ii][jj + 2] = c2;
            C[ii][jj + 3] = c3;
            C[ii][jj + 4] = c4;
            C[ii][jj + 5] = c5;
            C[ii][jj + 6] = c6;
            C[ii][jj + 7] = c7;
        }
    }
}

/*
 * mul - simple baseline multiply, not optimized for the cache. Kept for the
 * report's comparison (35908 misses on 32x32).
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

void registerFunctions()
{
    registerMulFunction(mul_submit, mul_submit_desc);
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - checks if C is the product of A and B.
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
