#ifndef MATRIX_MULT_H
#define MATRIX_MULT_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

/* Общие функции */
void generate_matrix(double *matrix, int rows, int cols);
void matrix_mult_seq(double *A, double *B, double *C, int n);

/* Алгоритм Кэннона для умножения матриц */
void cannon_algorithm(int rank, int size, int n, double *A, double *B, double *C);

#endif /* MATRIX_MULT_H */

