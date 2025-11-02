#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

/* Вычисление π методом Монте-Карло */
int main(int argc, char *argv[]) {
    int rank, size;
    long long int n_points;
    long long int local_points = 0;
    long long int local_in_circle = 0;
    long long int total_in_circle = 0;
    double x, y;
    double start_time, end_time;
    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    /* Парсинг аргументов командной строки */
    if (argc != 2) {
        if (rank == 0) {
            fprintf(stderr, "Использование: %s <количество_точек>\n", argv[0]);
        }
        MPI_Finalize();
        return 1;
    }
    
    n_points = atoll(argv[1]);
    
    /* Инициализация генератора случайных чисел с разными seed для каждого процесса */
    srand(time(NULL) + rank);
    
    /* Синхронизация перед началом измерения времени */
    MPI_Barrier(MPI_COMM_WORLD);
    start_time = MPI_Wtime();
    
    /* Каждый процесс обрабатывает свою порцию точек */
    local_points = n_points / size;
    if (rank < n_points % size) {
        local_points++;
    }
    
    /* Генерация случайных точек и проверка попадания в окружность */
    for (long long int i = 0; i < local_points; i++) {
        /* Генерация точки в квадрате [-1, 1] x [-1, 1] */
        x = (double)rand() / RAND_MAX * 2.0 - 1.0;
        y = (double)rand() / RAND_MAX * 2.0 - 1.0;
        
        /* Проверка попадания в единичную окружность */
        if (x * x + y * y <= 1.0) {
            local_in_circle++;
        }
    }
    
    /* Сбор результатов от всех процессов */
    MPI_Reduce(&local_in_circle, &total_in_circle, 1, MPI_LONG_LONG_INT, 
               MPI_SUM, 0, MPI_COMM_WORLD);
    
    end_time = MPI_Wtime();
    
    /* Вывод результатов на нулевом процессе */
    if (rank == 0) {
        double pi_estimate = 4.0 * (double)total_in_circle / (double)n_points;
        double execution_time = end_time - start_time;
        
        printf("Число процессов: %d\n", size);
        printf("Общее количество точек: %lld\n", n_points);
        printf("Точек в окружности: %lld\n", total_in_circle);
        printf("Оценка π: %.10f\n", pi_estimate);
        printf("Точное значение π: 3.141592653589793\n");
        printf("Ошибка: %.10f\n", pi_estimate - 3.141592653589793);
        printf("Время выполнения: %.6f секунд\n", execution_time);
        
        /* Дополнительный вывод для скрипта построения графиков */
        fprintf(stderr, "PROCESSES=%d TIME=%.6f POINTS=%lld\n", 
                size, execution_time, n_points);
    }
    
    MPI_Finalize();
    return 0;
}

