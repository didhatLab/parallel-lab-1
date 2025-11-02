#ifndef MATRIX_VECTOR_H
#define MATRIX_VECTOR_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

/* Общие функции */
void generate_matrix(double *matrix, int rows, int cols);
void generate_vector(double *vector, int size);
void matrix_vector_mult_seq(double *matrix, double *vector, double *result, 
                            int rows, int cols);

/* Алгоритмы умножения матрицы на вектор */
void algorithm_rows(int rank, int size, int n, double *A, double *x, double *y);
void algorithm_columns(int rank, int size, int n, double *A, double *x, double *y);
void algorithm_blocks(int rank, int size, int n, double *A, double *x, double *y);

#endif /* MATRIX_VECTOR_H */

