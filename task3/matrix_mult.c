#include "matrix_mult.h"
#include <time.h>

int main(int argc, char *argv[]) {
    int rank, size;
    double *A = NULL, *B = NULL, *C = NULL, *C_seq = NULL;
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
    
    /* Проверка, что количество процессов - полный квадрат */
    int grid_size = (int)sqrt((double)size);
    if (grid_size * grid_size != size && rank == 0) {
        fprintf(stderr, "Предупреждение: количество процессов (%d) не является полным квадратом.\n", size);
        fprintf(stderr, "Будет использовано только %d процессов (сетка %dx%d).\n", 
                grid_size * grid_size, grid_size, grid_size);
    }
    
    /* Инициализация генератора случайных чисел */
    srand(time(NULL) + rank);
    
    /* Выделение памяти только на нулевом процессе */
    if (rank == 0) {
        A = (double *)malloc(matrix_size * matrix_size * sizeof(double));
        B = (double *)malloc(matrix_size * matrix_size * sizeof(double));
        C = (double *)calloc(matrix_size * matrix_size, sizeof(double));
        C_seq = (double *)calloc(matrix_size * matrix_size, sizeof(double));
        
        /* Генерация данных */
        generate_matrix(A, matrix_size, matrix_size);
        generate_matrix(B, matrix_size, matrix_size);
    }
    
    /* Синхронизация и измерение времени */
    MPI_Barrier(MPI_COMM_WORLD);
    start_time = MPI_Wtime();
    
    if (rank == 0 && matrix_size < 100) {
        /* Последовательное вычисление для проверки на малых размерах */
        matrix_mult_seq(A, B, C_seq, matrix_size);
    }
    cannon_algorithm(rank, size, matrix_size, A, B, C);
    
    end_time = MPI_Wtime();
    
    /* Вывод результатов на нулевом процессе */
    if (rank == 0) {
        double execution_time = end_time - start_time;
        
        printf("Алгоритм: Кэннона (Cannon)\n");
        printf("Размер матрицы: %d x %d\n", matrix_size, matrix_size);
        printf("Количество процессов: %d\n", size);
        printf("Время выполнения: %.6f секунд\n", execution_time);
        
        fprintf(stderr, "ALGORITHM=cannon SIZE=%d PROCESSES=%d TIME=%.6f\n",
                matrix_size, size, execution_time);
        
        /* Проверка корректности на малых размерах */
        if (matrix_size < 100 && C_seq != NULL) {
            double error = 0.0;
            for (int i = 0; i < matrix_size; i++) {
                for (int j = 0; j < matrix_size; j++) {
                    double diff = C[i * matrix_size + j] - C_seq[i * matrix_size + j];
                    error += diff * diff;
                }
            }
            error = sqrt(error);
            if (error > 1e-6) {
                fprintf(stderr, "Предупреждение: ошибка = %.10f\n", error);
            }
        }
        
        free(A);
        free(B);
        free(C);
        if (C_seq) free(C_seq);
    }
    
    MPI_Finalize();
    return 0;
}

