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
 * Cache: s = 5, E = 1, b = 5.  Compute one 8x8 tile of C at a time.
 * For a fixed row t of B, B[t][j..j+7] is exactly one cache block, so it
 * is read once into eight registers and reused by all eight rows of the
 * tile.  A[k][t] is read once per row, and the partial sums stay in C.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, t;
    int b0, b1, b2, b3, b4, b5, b6, b7;
    int a;

    if (M != 32 || N != 32) {
        /* Fallback for any other size; only 32x32 is graded. */
        for (i = 0; i < N; i++) {
            for (j = 0; j < N; j++) {
                a = 0;
                for (k = 0; k < M; k++)
                    a += A[i][k] * B[k][j];
                C[i][j] = a;
            }
        }
        return;
    }

    for (i = 0; i < N; i += 8) {
        for (j = 0; j < N; j += 8) {
            /* The tile of C is accumulated in place, so start from zero. */
            for (k = i; k < i + 8; k++)
                for (t = j; t < j + 8; t++)
                    C[k][t] = 0;

            for (t = 0; t < M; t++) {
                b0 = B[t][j];
                b1 = B[t][j + 1];
                b2 = B[t][j + 2];
                b3 = B[t][j + 3];
                b4 = B[t][j + 4];
                b5 = B[t][j + 5];
                b6 = B[t][j + 6];
                b7 = B[t][j + 7];
                for (k = i; k < i + 8; k++) {
                    a = A[k][t];
                    C[k][j] += a * b0;
                    C[k][j + 1] += a * b1;
                    C[k][j + 2] += a * b2;
                    C[k][j + 3] += a * b3;
                    C[k][j + 4] += a * b4;
                    C[k][j + 5] += a * b5;
                    C[k][j + 6] += a * b6;
                    C[k][j + 7] += a * b7;
                }
            }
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
 * with the driver. At runtime, the driver will evaluate each of the
 * registered functions and summarize their performance. This is a
 * handy way to experiment with different multiply strategies.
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
