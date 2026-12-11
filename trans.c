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
 * Cache: s = 5, E = 1, b = 5.  One row of a 32-column matrix spans exactly
 * four 32-byte blocks, so rows four apart map to the same set.  Row-wise
 * blocking keeps the working set small; the special cases below also avoid
 * the conflict misses that appear along the diagonals.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k, t;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    if (M == 32 && N == 32) {
        /*
         * 8x8 blocking.  Each A row segment is one block; the eight values
         * are held in registers while they are written to eight B rows,
         * so a diagonal block does not re-fetch A after B evicts it.
         */
        for (i = 0; i < 32; i += 8) {
            for (j = 0; j < 32; j += 8) {
                for (k = i; k < i + 8; k++) {
                    a0 = A[k][j];
                    a1 = A[k][j + 1];
                    a2 = A[k][j + 2];
                    a3 = A[k][j + 3];
                    a4 = A[k][j + 4];
                    a5 = A[k][j + 5];
                    a6 = A[k][j + 6];
                    a7 = A[k][j + 7];
                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;
                    B[j + 4][k] = a4;
                    B[j + 5][k] = a5;
                    B[j + 6][k] = a6;
                    B[j + 7][k] = a7;
                }
            }
        }
        return;
    }

    if (M == 64 && N == 64) {
        /*
         * A row spans eight blocks, so rows four apart hit the same set.
         * Handle an 8x8 block as four 4x4 quadrants: read four A rows into
         * registers, write the two 4x4 destinations of the top half, then
         * use B's top half as a staging area for the bottom-left quadrant
         * before finishing the bottom-right one.
         */
        for (i = 0; i < 64; i += 8) {
            for (j = 0; j < 64; j += 8) {
                for (k = i; k < i + 4; k++) {
                    a0 = A[k][j];
                    a1 = A[k][j + 1];
                    a2 = A[k][j + 2];
                    a3 = A[k][j + 3];
                    a4 = A[k][j + 4];
                    a5 = A[k][j + 5];
                    a6 = A[k][j + 6];
                    a7 = A[k][j + 7];
                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;
                    B[j][k + 4] = a4;
                    B[j + 1][k + 4] = a5;
                    B[j + 2][k + 4] = a6;
                    B[j + 3][k + 4] = a7;
                }
                for (k = j; k < j + 4; k++) {
                    a0 = A[i + 4][k];
                    a1 = A[i + 5][k];
                    a2 = A[i + 6][k];
                    a3 = A[i + 7][k];
                    a4 = B[k][i + 4];
                    a5 = B[k][i + 5];
                    a6 = B[k][i + 6];
                    a7 = B[k][i + 7];
                    B[k][i + 4] = a0;
                    B[k][i + 5] = a1;
                    B[k][i + 6] = a2;
                    B[k][i + 7] = a3;
                    B[k + 4][i] = a4;
                    B[k + 4][i + 1] = a5;
                    B[k + 4][i + 2] = a6;
                    B[k + 4][i + 3] = a7;
                }
                for (k = i + 4; k < i + 8; k++) {
                    a0 = A[k][j + 4];
                    a1 = A[k][j + 5];
                    a2 = A[k][j + 6];
                    a3 = A[k][j + 7];
                    B[j + 4][k] = a0;
                    B[j + 5][k] = a1;
                    B[j + 6][k] = a2;
                    B[j + 7][k] = a3;
                }
            }
        }
        return;
    }

    /*
     * Other sizes (the 61x67 test).  Walking the whole column strip in one
     * block keeps each B row hot while its 17 columns are written; a height
     * of 128 simply covers every row of the test sizes in one pass.
     */
    for (i = 0; i < N; i += 128) {
        int ni = i + 128 < N ? i + 128 : N;
        for (j = 0; j < M; j += 17) {
            int nj = j + 17 < M ? j + 17 : M;
            for (k = i; k < ni; k++)
                for (t = j; t < nj; t++)
                    B[t][k] = A[k][t];
        }
    }
}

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
