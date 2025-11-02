#include "matrix_vector.h"
#include <time.h>

int main(int argc, char *argv[]) {
    int rank, size;
    double *A = NULL, *x = NULL, *y = NULL, *y_seq = NULL;
    double start_time, end_time;
    int matrix_size = 0;
    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    if (argc < 2) {
        if (rank == 0) {
            fprintf(stderr, "Использование: %s <размер_матрицы>\n", argv[0]);
        }
        MPI_Finalize();
        return 1;
    }
    
    matrix_size = atoi(argv[1]);
    
    if (matrix_size <= 0) {
        if (rank == 0) {
            fprintf(stderr, "Ошибка: неверные параметры\n");
        }
        MPI_Finalize();
        return 1;
    }
    
    /* Инициализация генератора случайных чисел */
    srand(time(NULL) + rank);
    
    /* Выделение памяти только на нулевом процессе */
    if (rank == 0) {
        A = (double *)malloc(matrix_size * matrix_size * sizeof(double));
        x = (double *)malloc(matrix_size * sizeof(double));
        y = (double *)calloc(matrix_size, sizeof(double));
        y_seq = (double *)calloc(matrix_size, sizeof(double));
        
        /* Генерация данных */
        generate_matrix(A, matrix_size, matrix_size);
        generate_vector(x, matrix_size);
    } else {
        x = (double *)malloc(matrix_size * sizeof(double));
    }
    
    /* Синхронизация и измерение времени */
    MPI_Barrier(MPI_COMM_WORLD);
    start_time = MPI_Wtime();
    
    if (rank == 0 && matrix_size < 100) {
        /* Последовательное вычисление для проверки на малых размерах */
        matrix_vector_mult_seq(A, x, y_seq, matrix_size, matrix_size);
    }
    algorithm_columns(rank, size, matrix_size, A, x, y);
    
    end_time = MPI_Wtime();
    
    /* Вывод результатов на нулевом процессе */
    if (rank == 0) {
        double execution_time = end_time - start_time;
        
        printf("Алгоритм: по столбцам\n");
        printf("Размер матрицы: %d x %d\n", matrix_size, matrix_size);
        printf("Количество процессов: %d\n", size);
        printf("Время выполнения: %.6f секунд\n", execution_time);
        
        /* Дополнительный вывод для скрипта построения графиков */
        fprintf(stderr, "ALGORITHM=2 SIZE=%d PROCESSES=%d TIME=%.6f\n", 
                matrix_size, size, execution_time);
        
        /* Проверка корректности на малых размерах */
        if (matrix_size < 100 && y_seq != NULL) {
            double error = 0.0;
            for (int i = 0; i < matrix_size; i++) {
                double diff = y[i] - y_seq[i];
                error += diff * diff;
            }
            error = sqrt(error);
            if (error > 1e-6) {
                fprintf(stderr, "Предупреждение: ошибка = %.10f\n", error);
            }
        }
    }
    
    /* Освобождение памяти */
    if (rank == 0) {
        free(A);
        free(y);
        if (y_seq) free(y_seq);
    }
    free(x);
    
    MPI_Finalize();
    return 0;
}
