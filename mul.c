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
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k;
    int s00, s01, s02, s03, s10, s11, s12, s13;
    int s20, s21, s22, s23, a0, a1, a2, b0;

    /* Hold a 3x4 output tile in 12 accumulators. Three A values and
       one B value use the remaining four permitted local integers. */
    for (i = 0; i + 2 < N; i += 3) {
        for (j = 0; j + 3 < N; j += 4) {
            s00 = s01 = s02 = s03 = 0;
            s10 = s11 = s12 = s13 = 0;
            s20 = s21 = s22 = s23 = 0;
            for (k = 0; k < M; ++k) {
                a0 = A[i][k];
                a1 = A[i + 1][k];
                a2 = A[i + 2][k];
                b0 = B[k][j];
                s00 += a0 * b0; s10 += a1 * b0; s20 += a2 * b0;
                b0 = B[k][j + 1];
                s01 += a0 * b0; s11 += a1 * b0; s21 += a2 * b0;
                b0 = B[k][j + 2];
                s02 += a0 * b0; s12 += a1 * b0; s22 += a2 * b0;
                b0 = B[k][j + 3];
                s03 += a0 * b0; s13 += a1 * b0; s23 += a2 * b0;
            }
            C[i][j] = s00;
            C[i][j + 1] = s01;
            C[i][j + 2] = s02;
            C[i][j + 3] = s03;
            C[i + 1][j] = s10;
            C[i + 1][j + 1] = s11;
            C[i + 1][j + 2] = s12;
            C[i + 1][j + 3] = s13;
            C[i + 2][j] = s20;
            C[i + 2][j + 1] = s21;
            C[i + 2][j + 2] = s22;
            C[i + 2][j + 3] = s23;
        }
        /* Handle the remaining columns without reading past the edge. */
        for (; j < N; ++j) {
            s00 = s10 = s20 = 0;
            for (k = 0; k < M; ++k) {
                b0 = B[k][j];
                s00 += A[i][k] * b0;
                s10 += A[i + 1][k] * b0;
                s20 += A[i + 2][k] * b0;
            }
            C[i][j] = s00;
            C[i + 1][j] = s10;
            C[i + 2][j] = s20;
        }
    }
    /* Finish one or two remaining rows using whole cache lines of B. */
    for (; i < N; ++i) {
        for (j = 0; j + 7 < N; j += 8) {
            s00 = s01 = s02 = s03 = s10 = s11 = s12 = s13 = 0;
            for (k = 0; k < M; ++k) {
                a0 = A[i][k];
                s00 += a0 * B[k][j];     s01 += a0 * B[k][j + 1];
                s02 += a0 * B[k][j + 2]; s03 += a0 * B[k][j + 3];
                s10 += a0 * B[k][j + 4]; s11 += a0 * B[k][j + 5];
                s12 += a0 * B[k][j + 6]; s13 += a0 * B[k][j + 7];
            }
            C[i][j] = s00;     C[i][j + 1] = s01;
            C[i][j + 2] = s02; C[i][j + 3] = s03;
            C[i][j + 4] = s10; C[i][j + 5] = s11;
            C[i][j + 6] = s12; C[i][j + 7] = s13;
        }
        for (; j < N; ++j) {
            s00 = 0;
            for (k = 0; k < M; ++k)
                s00 += A[i][k] * B[k][j];
            C[i][j] = s00;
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
