#include "matrix_mult.h"
#include <time.h>

/* Генерация случайной матрицы */
void generate_matrix(double *matrix, int rows, int cols) {
    for (int i = 0; i < rows * cols; i++) {
        matrix[i] = (double)rand() / RAND_MAX * 10.0 - 5.0;
    }
}

/* Последовательное умножение матриц C = A * B (для проверки) */
void matrix_mult_seq(double *A, double *B, double *C, int n) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            C[i * n + j] = 0.0;
            for (int k = 0; k < n; k++) {
                C[i * n + j] += A[i * n + k] * B[k * n + j];
            }
        }
    }
}

