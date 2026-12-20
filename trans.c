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
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, r, c;
    int v0, v1, v2, v3, v4, v5, v6, v7;

    if ((M == 32 && N == 32) || (M == 64 && N == 64)) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                /* Read a full cache line before touching B. */
                for (r = i; r < i + (M == 32 ? 8 : 4); ++r) {
                    v0 = A[r][j];
                    v1 = A[r][j+1];
                    v2 = A[r][j+2];
                    v3 = A[r][j+3];
                    v4 = A[r][j+4];
                    v5 = A[r][j+5];
                    v6 = A[r][j+6];
                    v7 = A[r][j+7];
                    B[j][r] = v0;
                    B[j+1][r] = v1;
                    B[j+2][r] = v2;
                    B[j+3][r] = v3;
                    if (M == 32) {
                        B[j+4][r] = v4;
                        B[j+5][r] = v5;
                        B[j+6][r] = v6;
                        B[j+7][r] = v7;
                    } else {
                        /* Park the upper-right quadrant next to the first. */
                        B[j][r+4] = v4;
                        B[j+1][r+4] = v5;
                        B[j+2][r+4] = v6;
                        B[j+3][r+4] = v7;
                    }
                }
                if (M == 32)
                    continue;

                /* Finish each top row of B before writing its conflicting row. */
                for (c = 0; c < 4; ++c) {
                    v0 = A[i+4][j+c];
                    v1 = A[i+5][j+c];
                    v2 = A[i+6][j+c];
                    v3 = A[i+7][j+c];
                    v4 = B[j+c][i+4];
                    v5 = B[j+c][i+5];
                    v6 = B[j+c][i+6];
                    v7 = B[j+c][i+7];
                    B[j+c][i+4] = v0;
                    B[j+c][i+5] = v1;
                    B[j+c][i+6] = v2;
                    B[j+c][i+7] = v3;
                    B[j+c+4][i] = v4;
                    B[j+c+4][i+1] = v5;
                    B[j+c+4][i+2] = v6;
                    B[j+c+4][i+3] = v7;
                }
                for (r = i+4; r < i+8; ++r) {
                    v0 = A[r][j+4];
                    v1 = A[r][j+5];
                    v2 = A[r][j+6];
                    v3 = A[r][j+7];
                    B[j+4][r] = v0;
                    B[j+5][r] = v1;
                    B[j+6][r] = v2;
                    B[j+7][r] = v3;
                }
            }
        }
    } else {
        /* A narrow tile keeps only four output rows active. */
        for (i = 0; i < N; i += 17) {
            for (j = 0; j + 4 <= M; j += 4) {
                for (r = i; r < i + 17 && r < N; ++r) {
                    v0 = A[r][j];
                    v1 = A[r][j+1];
                    v2 = A[r][j+2];
                    v3 = A[r][j+3];
                    B[j][r] = v0;
                    B[j+1][r] = v1;
                    B[j+2][r] = v2;
                    B[j+3][r] = v3;
                }
            }
            for (; j < M; ++j)
                for (r = i; r < i + 17 && r < N; ++r)
                    B[j][r] = A[r][j];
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
