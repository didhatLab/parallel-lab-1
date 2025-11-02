#include "matrix_vector.h"
#include <time.h>

/* Генерация случайной матрицы */
void generate_matrix(double *matrix, int rows, int cols) {
    for (int i = 0; i < rows * cols; i++) {
        matrix[i] = (double)rand() / RAND_MAX * 10.0 - 5.0;
    }
}

/* Генерация случайного вектора */
void generate_vector(double *vector, int size) {
    for (int i = 0; i < size; i++) {
        vector[i] = (double)rand() / RAND_MAX * 10.0 - 5.0;
    }
}

/* Умножение матрицы на вектор (последовательная версия для проверки) */
void matrix_vector_mult_seq(double *matrix, double *vector, double *result, 
                            int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        result[i] = 0.0;
        for (int j = 0; j < cols; j++) {
            result[i] += matrix[i * cols + j] * vector[j];
        }
    }
}

