#include "matrix_mult.h"
#include <math.h>
#include <string.h>

int main(int argc, char *argv[]) {
    int rank, size;
    double *A = NULL, *B = NULL, *C = NULL, *C_seq = NULL;
    int n;
    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    /* Тестируем разные размеры матриц */
    int test_sizes[] = {10, 20, 50, 100};
    int num_tests = sizeof(test_sizes) / sizeof(test_sizes[0]);
    int passed = 0;
    int failed = 0;
    
    for (int test_idx = 0; test_idx < num_tests; test_idx++) {
        n = test_sizes[test_idx];
        
        /* Выделение памяти только на нулевом процессе */
        if (rank == 0) {
            A = (double *)malloc(n * n * sizeof(double));
            B = (double *)malloc(n * n * sizeof(double));
            C = (double *)calloc(n * n, sizeof(double));
            C_seq = (double *)calloc(n * n, sizeof(double));
            
            /* Генерация тестовых данных */
            generate_matrix(A, n, n);
            generate_matrix(B, n, n);
            
            /* Последовательное умножение для сравнения */
            matrix_mult_seq(A, B, C_seq, n);
        }
        
        /* Параллельное умножение */
        cannon_algorithm(rank, size, n, A, B, C);
        
        /* Проверка результатов на нулевом процессе */
        if (rank == 0) {
            double max_error = 0.0;
            double total_error = 0.0;
            
            for (int i = 0; i < n; i++) {
                for (int j = 0; j < n; j++) {
                    double diff = fabs(C[i * n + j] - C_seq[i * n + j]);
                    if (diff > max_error) {
                        max_error = diff;
                    }
                    total_error += diff * diff;
                }
            }
            
            total_error = sqrt(total_error);
            
            /* Проверка корректности */
            if (max_error < 1e-6) {
                printf("✓ Тест для размера %dx%d пройден (макс. ошибка: %.2e)\n", 
                       n, n, max_error);
                passed++;
            } else {
                printf("✗ Тест для размера %dx%d провален (макс. ошибка: %.2e, общая ошибка: %.2e)\n", 
                       n, n, max_error, total_error);
                failed++;
            }
            
            free(A);
            free(B);
            free(C);
            free(C_seq);
            
            A = NULL;
            B = NULL;
            C = NULL;
            C_seq = NULL;
        }
    }
    
    if (rank == 0) {
        printf("\nИтого: пройдено %d, провалено %d из %d тестов\n", 
               passed, failed, num_tests);
        
        if (failed == 0) {
            printf("Все тесты пройдены успешно!\n");
        }
    }
    
    MPI_Finalize();
    return (failed == 0) ? 0 : 1;
}

