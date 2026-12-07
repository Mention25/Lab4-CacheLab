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
    if (M == 64 && N == 64) {
        int a0, a1, a2, a3, a4, a5, a6, a7;
        for (int row = 0; row < N; row += 8) {
            for (int col = 0; col < M; col += 8) {
                /* B rows four apart map to the same sets. Stage the upper
                 * right quadrant beside the upper left transposed quadrant. */
                for (int r = row; r < row + 4; ++r) {
                    a0 = A[r][col];
                    a1 = A[r][col + 1];
                    a2 = A[r][col + 2];
                    a3 = A[r][col + 3];
                    a4 = A[r][col + 4];
                    a5 = A[r][col + 5];
                    a6 = A[r][col + 6];
                    a7 = A[r][col + 7];
                    B[col][r] = a0;
                    B[col + 1][r] = a1;
                    B[col + 2][r] = a2;
                    B[col + 3][r] = a3;
                    B[col][r + 4] = a4;
                    B[col + 1][r + 4] = a5;
                    B[col + 2][r + 4] = a6;
                    B[col + 3][r + 4] = a7;
                }
                /* Recover the staged values before filling their slots from A. */
                for (int c = col; c < col + 4; ++c) {
                    a0 = A[row + 4][c];
                    a1 = A[row + 5][c];
                    a2 = A[row + 6][c];
                    a3 = A[row + 7][c];
                    a4 = B[c][row + 4];
                    a5 = B[c][row + 5];
                    a6 = B[c][row + 6];
                    a7 = B[c][row + 7];
                    B[c][row + 4] = a0;
                    B[c][row + 5] = a1;
                    B[c][row + 6] = a2;
                    B[c][row + 7] = a3;
                    B[c + 4][row] = a4;
                    B[c + 4][row + 1] = a5;
                    B[c + 4][row + 2] = a6;
                    B[c + 4][row + 3] = a7;
                }
                for (int r = row + 4; r < row + 8; ++r) {
                    a0 = A[r][col + 4];
                    a1 = A[r][col + 5];
                    a2 = A[r][col + 6];
                    a3 = A[r][col + 7];
                    B[col + 4][r] = a0;
                    B[col + 5][r] = a1;
                    B[col + 6][r] = a2;
                    B[col + 7][r] = a3;
                }
            }
        }
        return;
    }

    int tile = M == 32 && N == 32 ? 8 : 17;
    for (int row = 0; row < N; row += tile) {
        for (int col = 0; col < M; col += tile) {
            for (int r = row; r < row + tile && r < N; ++r) {
                int diagonal = 0;
                for (int c = col; c < col + tile && c < M; ++c) {
                    if (r == c)
                        diagonal = A[r][c];
                    else
                        B[c][r] = A[r][c];
                }
                /* Finish reading the source row before a diagonal write
                 * can evict its cache line. */
                if (r >= col && r < col + tile && r < M)
                    B[r][r] = diagonal;
            }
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

