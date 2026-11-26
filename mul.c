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

/* sum of A[i][k..k+7] (in a0..a7) times column c of B rows k..k+7 */
#define DOT(k, c) (a0 * B[k][c] + a1 * B[(k) + 1][c] + a2 * B[(k) + 2][c] + \
                   a3 * B[(k) + 3][c] + a4 * B[(k) + 4][c] + \
                   a5 * B[(k) + 5][c] + a6 * B[(k) + 6][c] + a7 * B[(k) + 7][c])

void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k;
    int a0, a1, a2, a3, a4, a5, a6, a7;
    int s0, s1, s2, s3, s4, s5, s6, s7;

    if (M % 8 != 0 || N % 8 != 0) {
        for (i = 0; i < N; i++) {
            for (j = 0; j < N; j++)
                C[i][j] = 0;
            for (k = 0; k < M; k++)
                for (j = 0; j < N; j++)
                    C[i][j] += A[i][k] * B[k][j];
        }
        return;
    }

    for (k = 0; k < M; k += 8)
        for (i = 0; i < N; i++) {
            a0 = A[i][k];     a1 = A[i][k + 1];
            a2 = A[i][k + 2]; a3 = A[i][k + 3];
            a4 = A[i][k + 4]; a5 = A[i][k + 5];
            a6 = A[i][k + 6]; a7 = A[i][k + 7];
            for (j = 0; j < N; j += 8) {
                s0 = DOT(k, j);     s1 = DOT(k, j + 1);
                s2 = DOT(k, j + 2); s3 = DOT(k, j + 3);
                s4 = DOT(k, j + 4); s5 = DOT(k, j + 5);
                s6 = DOT(k, j + 6); s7 = DOT(k, j + 7);
                if (k == 0) {
                    C[i][j] = s0;     C[i][j + 1] = s1;
                    C[i][j + 2] = s2; C[i][j + 3] = s3;
                    C[i][j + 4] = s4; C[i][j + 5] = s5;
                    C[i][j + 6] = s6; C[i][j + 7] = s7;
                } else {
                    C[i][j] += s0;     C[i][j + 1] += s1;
                    C[i][j + 2] += s2; C[i][j + 3] += s3;
                    C[i][j + 4] += s4; C[i][j + 5] += s5;
                    C[i][j + 6] += s6; C[i][j + 7] += s7;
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
