#include "matrix_vector.h"
#include <string.h>

/* Вычисление максимальной относительной ошибки */
double compute_error(double *computed, double *expected, int size) {
    double max_error = 0.0;
    
    for (int i = 0; i < size; i++) {
        double abs_error = fabs(computed[i] - expected[i]);
        double abs_val = fabs(expected[i]);
        
        if (abs_val > 1e-10) {
            double rel_error = abs_error / abs_val;
            if (rel_error > max_error) {
                max_error = rel_error;
            }
        } else {
            if (abs_error > max_error) {
                max_error = abs_error;
            }
        }
    }
    
    return max_error;
}

int main(int argc, char *argv[]) {
    int rank, size;
    int test_sizes[] = {10, 50, 100, 200};
    int num_tests = sizeof(test_sizes) / sizeof(test_sizes[0]);
    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    if (rank == 0) {
        printf("========================================\n");
        printf("ЮНИТ-ТЕСТЫ АЛГОРИТМОВ УМНОЖЕНИЯ МАТРИЦЫ НА ВЕКТОР\n");
        printf("========================================\n");
        printf("Количество процессов: %d\n", size);
        printf("\n");
    }
    
    int all_passed = 1;
    
    /* Тестируем каждый алгоритм */
    for (int test_idx = 0; test_idx < num_tests; test_idx++) {
        int n = test_sizes[test_idx];
        
        if (rank == 0) {
            printf("Тестовый размер матрицы: %dx%d\n", n, n);
        }
        
        double *A = NULL, *x = NULL, *expected_y = NULL, *y = NULL;
        
        if (rank == 0) {
            A = (double *)malloc(n * n * sizeof(double));
            x = (double *)malloc(n * sizeof(double));
            expected_y = (double *)calloc(n, sizeof(double));
            y = (double *)calloc(n, sizeof(double));
            
            /* Генерация тестовых данных */
            srand(12345);  /* Фиксированный seed для воспроизводимости */
            generate_matrix(A, n, n);
            generate_vector(x, n);
            
            /* Вычисление эталонного результата */
            matrix_vector_mult_seq(A, x, expected_y, n, n);
        } else {
            x = (double *)malloc(n * sizeof(double));
        }
        
        /* Тест 1: Алгоритм по строкам */
        if (rank == 0) {
            printf("  Тест 1: Алгоритм по строкам... ");
            fflush(stdout);
        }
        if (rank == 0) {
            memset(y, 0, n * sizeof(double));
        }
        algorithm_rows(rank, size, n, A, x, y);
        int result1 = 1;
        if (rank == 0) {
            double error = compute_error(y, expected_y, n);
            result1 = (error < 1e-10) ? 1 : 0;
            if (!result1) {
                printf("✗ ПРОВАЛЕН (ошибка = %.2e)\n", error);
                printf("  Первые 5 элементов:\n");
                for (int i = 0; i < 5 && i < n; i++) {
                    printf("    [%d] вычислено=%.10f, ожидается=%.10f, разница=%.2e\n", 
                           i, y[i], expected_y[i], fabs(y[i] - expected_y[i]));
                }
                all_passed = 0;
            } else {
                printf("✓ ПРОЙДЕН\n");
            }
        }
        MPI_Barrier(MPI_COMM_WORLD);
        
        /* Тест 2: Алгоритм по столбцам */
        if (rank == 0) {
            printf("  Тест 2: Алгоритм по столбцам... ");
            fflush(stdout);
        }
        if (rank == 0) {
            memset(y, 0, n * sizeof(double));
        }
        algorithm_columns(rank, size, n, A, x, y);
        int result2 = 1;
        if (rank == 0) {
            double error = compute_error(y, expected_y, n);
            result2 = (error < 1e-10) ? 1 : 0;
            if (!result2) {
                printf("✗ ПРОВАЛЕН (ошибка = %.2e)\n", error);
                printf("  Первые 5 элементов:\n");
                for (int i = 0; i < 5 && i < n; i++) {
                    printf("    [%d] вычислено=%.10f, ожидается=%.10f, разница=%.2e\n", 
                           i, y[i], expected_y[i], fabs(y[i] - expected_y[i]));
                }
                all_passed = 0;
            } else {
                printf("✓ ПРОЙДЕН\n");
            }
        }
        MPI_Barrier(MPI_COMM_WORLD);
        
        /* Тест 3: Алгоритм по блокам */
        if (rank == 0) {
            printf("  Тест 3: Алгоритм по блокам... ");
            fflush(stdout);
        }
        if (rank == 0) {
            memset(y, 0, n * sizeof(double));
        }
        algorithm_blocks(rank, size, n, A, x, y);
        int result3 = 1;
        if (rank == 0) {
            double error = compute_error(y, expected_y, n);
            result3 = (error < 1e-10) ? 1 : 0;
            if (!result3) {
                printf("✗ ПРОВАЛЕН (ошибка = %.2e)\n", error);
                printf("  Первые 5 элементов:\n");
                for (int i = 0; i < 5 && i < n; i++) {
                    printf("    [%d] вычислено=%.10f, ожидается=%.10f, разница=%.2e\n", 
                           i, y[i], expected_y[i], fabs(y[i] - expected_y[i]));
                }
                all_passed = 0;
            } else {
                printf("✓ ПРОЙДЕН\n");
            }
        }
        MPI_Barrier(MPI_COMM_WORLD);
        
        if (rank == 0) {
            printf("\n");
        }
        
        /* Освобождение памяти */
        if (rank == 0) {
            free(A);
            free(expected_y);
            free(y);
        }
        free(x);
    }
    
    if (rank == 0) {
        printf("========================================\n");
        if (all_passed) {
            printf("✓ ВСЕ ТЕСТЫ ПРОЙДЕНЫ УСПЕШНО!\n");
        } else {
            printf("✗ НЕКОТОРЫЕ ТЕСТЫ ПРОВАЛЕНЫ\n");
        }
        printf("========================================\n");
    }
    
    MPI_Finalize();
    return all_passed ? 0 : 1;
}
