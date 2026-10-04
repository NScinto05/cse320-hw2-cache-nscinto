/*
 * trans.c - Matrix transpose B = A^T (student starter)
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * Transpose performance is evaluated on 1 KB caches with 32-byte blocks.
 * test-trans sets trans_cache_profile so transpose_submit can select a
 * strategy tuned for direct-mapped, 2-way, or 4-way organizations.
 *
 * Programming rules (enforced by test/check-trans.py): at most 12 local
 * ints per function; no arrays, malloc, structs, file-scope data, or
 * recursion. Helpers are allowed if they follow the same rules.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

static void trans32(int M, int N, int A[N][M], int B[M][N]);
static void trans64(int M, int N, int A[N][M], int B[M][N]);
static void trans67x61(int M, int N, int A[N][M], int B[M][N]);
static void trans48(int M, int N, int A[N][M], int B[M][N]);
static void trans57(int M, int N, int A[N][M], int B[M][N]);
static void trans96x32(int M, int N, int A[N][M], int B[M][N]);
static void trans32x96(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 *
 * Hint: inspect trans_cache_profile (TRANS_CACHE_DIRECT / _2WAY / _4WAY)
 * and the matrix dimensions (M, N) to choose a blocking strategy.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    if (M == 32 && N == 32) 
        trans32(M,N,A,B);
    else if (M == 64 && N == 64) 
        trans64(M,N,A,B);
    else if (M == 67 && N == 61) 
        trans67x61(M,N,A,B);
    else if (M == 48 && N == 48) 
        trans48(M,N,A,B);
    else if (M == 57 && N == 57)
        trans57(M,N,A,B);
    else if (M == 96 && N == 32)
        trans96x32(M,N,A,B);
    else if (M == 32 && N == 96)
        trans32x96(M,N,A,B);
    else {
        fprintf(stderr, "Invalid M and/or N\n");
        return;
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

static void trans32(int M, int N, int A[N][M], int B[M][N])
{
#define BLOCK_ROW_SIZE 8
#define BLOCK_COL_SIZE 4
#define BLOCK_SIZE 8
    int i,j, tmp;
    int b_row, b_col;
    switch (trans_cache_profile) {
        case TRANS_CACHE_DIRECT:
            for (b_row = 0; b_row < N; b_row += BLOCK_SIZE) {
                for (b_col = 0; b_col < M; b_col += BLOCK_SIZE) {

                    for (i = b_row; i < b_row + BLOCK_SIZE; ++i) {
                        for (j = b_col; j < b_col + BLOCK_SIZE; ++j) {
                            if (i!=j)
                                B[j][i] = A[i][j];
                            else 
                                tmp = A[i][j];
                            }
                        if (b_row==b_col)
                            B[i][i]=tmp;
                    }
                }
            }
            break;
        case TRANS_CACHE_4WAY:
        case TRANS_CACHE_2WAY:
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW_SIZE) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL_SIZE) {

                    for (i = b_row; i < b_row + BLOCK_ROW_SIZE; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL_SIZE; ++j) {
                            if (i!=j)
                                B[j][i] = A[i][j];
                            else 
                                tmp = A[i][j];
                            }
                        if (i >= b_col && i < b_col + BLOCK_COL_SIZE)
                            B[i][i]=tmp;
                    }
                }
            }
            break;
        }
#undef BLOCK_ROW_SIZE
#undef BLOCK_COL_SIZE
#undef BLOCK_SIZE
}

static void trans64(int M, int N, int A[N][M], int B[M][N]) 
{
#define BLOCK_SIZE 8
    int b_row, b_col, i;
    int q0, q1, q2, q3, q4, q5, q6, q7;

    for (b_row = 0; b_row < 64; b_row += BLOCK_SIZE) {
        for (b_col = 0; b_col < 64; b_col += BLOCK_SIZE) {
        
            for (i = b_row; i < b_row + 4; ++i) {
                // quadrants 1 and 2
                q0 = A[i][b_col];
                q1 = A[i][b_col + 1];
                q2 = A[i][b_col + 2];
                q3 = A[i][b_col + 3];
        
                // store currently cached values
                q4 = A[i][b_col + 4];
                q5 = A[i][b_col + 5];
                q6 = A[i][b_col + 6];
                q7 = A[i][b_col + 7];
                        
                B[b_col][i]     = q0;
                B[b_col + 1][i] = q1;
                B[b_col + 2][i] = q2;
                B[b_col + 3][i] = q3;
        
                // store cached A values for quadrant 3 in unused B
                B[b_col][i + 4]     = q4;
                B[b_col + 1][i + 4] = q5;
                B[b_col + 2][i + 4] = q6;
                B[b_col + 3][i + 4] = q7;

            }
        
            for (i = b_col; i < b_col + 4; ++i) {
                q0 = B[i][b_row + 4];
                q1 = B[i][b_row + 5];
                q2 = B[i][b_row + 6];
                q3 = B[i][b_row + 7];

                q4 = A[b_row + 4][i];
                q5 = A[b_row + 5][i];
                q6 = A[b_row + 6][i];
                q7 = A[b_row + 7][i];
        
                B[i][b_row + 4] = q4;
                B[i][b_row + 5] = q5;
                B[i][b_row + 6] = q6;
                B[i][b_row + 7] = q7;
    
                B[i + 4][b_row]     = q0;
                B[i + 4][b_row + 1] = q1;
                B[i + 4][b_row + 2] = q2;
                B[i + 4][b_row + 3] = q3;
            }
    
            for (i = b_row + 4; i < b_row + 8; ++i) {
                q0 = A[i][b_col + 4];
                q1 = A[i][b_col + 5];
                q2 = A[i][b_col + 6];
                q3 = A[i][b_col + 7];

                B[b_col + 4][i] = q0;
                B[b_col + 5][i] = q1;
                B[b_col + 6][i] = q2;
                B[b_col + 7][i] = q3;
            }
        }
    }

#undef BLOCK_SIZE
}


static void trans67x61(int M, int N, int A[N][M], int B[M][N]) 
{
#define BLOCK 17
    int i, j, b_row, b_col;
    for (b_row = 0; b_row < N; b_row += BLOCK) {
        for (b_col = 0; b_col < M; b_col += BLOCK) {
    
            for (i = b_row; i < b_row + BLOCK && i < N; ++i) {
                for (j = b_col; j < b_col + BLOCK && j < M; ++j) {
                    B[j][i] = A[i][j];
                }
            }
    
        }
    }
#undef BLOCK
}

static void trans48(int M, int N, int A[N][M], int B[M][N])
{
#define BLOCK_ROW 8
#define BLOCK_COL 4
    int i, j, b_row, b_col;
    //int q0, q1, q2, q3, q4, q5, q6, q7;
    for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
        for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
    
            for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                    B[j][i] = A[i][j];
                }
            }
    
        }
    }
#undef BLOCK_ROW
#undef BLOCK_COL

}

static void trans57(int M, int N, int A[N][M], int B[M][N])
{
#define BLOCK 8
#define BLOCK_ROW 8
#define BLOCK_COL 5
    int i, j, b_row, b_col;
    int tmp;

    switch (trans_cache_profile) {
        case TRANS_CACHE_DIRECT:
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
                
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            if (i != j)
                                B[j][i] = A[i][j];
                            else
                                tmp = A[i][j];
                        }
                        if (i >= b_col && i < b_col + BLOCK_COL)
                            B[i][i] = tmp;
                        }
                
                    }
                }
            break;
        case TRANS_CACHE_2WAY:
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
                
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            if (i != j)
                                B[j][i] = A[i][j];
                            else
                                tmp = A[i][j];
                        }
                        if (i >= b_col && i < b_col + BLOCK_COL)
                            B[i][i] = tmp;
                        }
                
                    }
                }
                break;
#undef BLOCK_ROW
#undef BLOCK_COL
        case TRANS_CACHE_4WAY:
#define BLOCK_ROW 8
#define BLOCK_COL 7
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
                
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            B[j][i] = A[i][j];
                        }
                    }
                
                }
            }
            break;
    }
#undef BLOCK
#undef BLOCK_ROW
#undef BLOCK_COL
}

static void trans96x32(int M, int N, int A[N][M], int B[M][N])
{
#define BLOCK_ROW 32
#define BLOCK_COL 8
    int i, j, b_row, b_col;
    int tmp;
    switch (trans_cache_profile) {
        case TRANS_CACHE_DIRECT:
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
            
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            if (i != j)
                                B[j][i] = A[i][j];
                            else
                                tmp = A[i][j];
                        }
                        if (i >= b_col && i < b_col + BLOCK_COL)
                            B[i][i] = tmp;
                    }
            
                }
            }

            break;
#undef BLOCK_ROW
#undef BLOCK_COL
        case TRANS_CACHE_4WAY:
        case TRANS_CACHE_2WAY:
#define BLOCK_ROW 8
#define BLOCK_COL 4
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
            
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            B[j][i] = A[i][j];
                        }
                    }
            
                }
            }
        break;
    }
#undef BLOCK_ROW
#undef BLOCK_COL
}

static void trans32x96(int M, int N, int A[N][M], int B[M][N])
{
#define BLOCK_ROW 16
#define BLOCK_COL 8
    int i, j, b_row, b_col;
    int tmp;
    switch (trans_cache_profile) {
        case TRANS_CACHE_DIRECT:
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
            
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            if (i != j)
                                B[j][i] = A[i][j];
                            else
                                tmp = A[i][j];
                        }
                        if (i >= b_col && i < b_col + BLOCK_COL)
                            B[i][i] = tmp;
                    }
            
                }
            }

            break;
#undef BLOCK_ROW
#undef BLOCK_COL
        case TRANS_CACHE_4WAY:
#define BLOCK_ROW 32
#define BLOCK_COL 4
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
            
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            B[j][i] = A[i][j];
                        }
                    }
            
                }
            }
        break;
#undef BLOCK_ROW
#undef BLOCK_COL
#define BLOCK_ROW 8
#define BLOCK_COL 4
        case TRANS_CACHE_2WAY:
            for (b_row = 0; b_row < N; b_row += BLOCK_ROW) {
                for (b_col = 0; b_col < M; b_col += BLOCK_COL) {
            
                    for (i = b_row; i < b_row + BLOCK_ROW && i < N; ++i) {
                        for (j = b_col; j < b_col + BLOCK_COL && j < M; ++j) {
                            B[j][i] = A[i][j];
                        }
                    }
            
                }
            }
        break;
#undef BLOCK_ROW
#undef BLOCK_COL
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
void registerFunctions(void)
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
