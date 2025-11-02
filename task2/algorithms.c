#include "matrix_vector.h"
#include <time.h>
#include <string.h>

/* Алгоритм: Разбиение по строкам */
void algorithm_rows(int rank, int size, int n, double *A, double *x, double *y) {
    int rows_per_proc = n / size;
    int remainder = n % size;
    int local_rows = rows_per_proc + (rank < remainder ? 1 : 0);
    
    /* Выделение памяти для локальных данных */
    double *local_A = (double *)malloc(local_rows * n * sizeof(double));
    double *local_y = (double *)calloc(local_rows, sizeof(double));
    
    /* Распределение строк матрицы */
    int *sendcounts = (int *)malloc(size * sizeof(int));
    int *displs = (int *)malloc(size * sizeof(int));
    
    if (sendcounts == NULL || displs == NULL) {
        fprintf(stderr, "Ошибка выделения памяти\n");
        return;
    }
    
    for (int i = 0; i < size; i++) {
        sendcounts[i] = (rows_per_proc + (i < remainder ? 1 : 0)) * n * sizeof(double);
        displs[i] = ((i * rows_per_proc + (i < remainder ? i : remainder)) * n) * sizeof(double);
    }
    
    MPI_Scatterv(A, sendcounts, displs, MPI_BYTE, local_A, 
                 local_rows * n * sizeof(double), MPI_BYTE, 0, MPI_COMM_WORLD);
    
    /* Распределение вектора x всем процессам */
    MPI_Bcast(x, n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    /* Локальное умножение */
    for (int i = 0; i < local_rows; i++) {
        local_y[i] = 0.0;
        for (int j = 0; j < n; j++) {
            local_y[i] += local_A[i * n + j] * x[j];
        }
    }
    
    /* Сбор результатов */
    int *recvcounts = (int *)malloc(size * sizeof(int));
    int *recvdispls = (int *)malloc(size * sizeof(int));
    
    for (int i = 0; i < size; i++) {
        recvcounts[i] = rows_per_proc + (i < remainder ? 1 : 0);
        recvdispls[i] = i * rows_per_proc + (i < remainder ? i : remainder);
    }
    
    MPI_Gatherv(local_y, local_rows, MPI_DOUBLE, y, recvcounts, recvdispls, 
                MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    free(local_A);
    free(local_y);
    free(sendcounts);
    free(displs);
    free(recvcounts);
    free(recvdispls);
}

/* Алгоритм: Разбиение по столбцам */
void algorithm_columns(int rank, int size, int n, double *A, double *x, double *y) {
    int cols_per_proc = n / size;
    int remainder = n % size;
    int local_cols = cols_per_proc + (rank < remainder ? 1 : 0);
    
    /* Выделение памяти для локальных данных */
    double *local_A = (double *)malloc(n * local_cols * sizeof(double));
    double *local_x = (double *)malloc(local_cols * sizeof(double));
    double *local_partial = (double *)calloc(n, sizeof(double));
    
    /* Распределение столбцов матрицы */
    int col_start = rank * cols_per_proc + (rank < remainder ? rank : remainder);
    
    /* Распределение столбцов матрицы A: процесс 0 отправляет нужные столбцы каждому процессу */
    if (rank == 0) {
        /* Процесс 0 заполняет свои данные */
        for (int row = 0; row < n; row++) {
            for (int col = 0; col < local_cols; col++) {
                local_A[row * local_cols + col] = A[row * n + (col_start + col)];
            }
        }
        
        /* Процесс 0 отправляет данные остальным процессам */
        for (int proc = 1; proc < size; proc++) {
            int proc_cols = cols_per_proc + (proc < remainder ? 1 : 0);
            int proc_col_start = proc * cols_per_proc + (proc < remainder ? proc : remainder);
            
            double *proc_A = (double *)malloc(n * proc_cols * sizeof(double));
            for (int row = 0; row < n; row++) {
                for (int col = 0; col < proc_cols; col++) {
                    proc_A[row * proc_cols + col] = A[row * n + (proc_col_start + col)];
                }
            }
            MPI_Send(proc_A, n * proc_cols, MPI_DOUBLE, proc, 0, MPI_COMM_WORLD);
            free(proc_A);
        }
    } else {
        /* Остальные процессы получают свои столбцы */
        MPI_Recv(local_A, n * local_cols, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    
    /* Распределение соответствующих элементов вектора x */
    if (rank == 0) {
        for (int i = 0; i < local_cols; i++) {
            local_x[i] = x[col_start + i];
        }
        for (int proc = 1; proc < size; proc++) {
            int proc_cols = cols_per_proc + (proc < remainder ? 1 : 0);
            int proc_col_start = proc * cols_per_proc + (proc < remainder ? proc : remainder);
            double *proc_x = (double *)malloc(proc_cols * sizeof(double));
            for (int i = 0; i < proc_cols; i++) {
                proc_x[i] = x[proc_col_start + i];
            }
            MPI_Send(proc_x, proc_cols, MPI_DOUBLE, proc, 1, MPI_COMM_WORLD);
            free(proc_x);
        }
    } else {
        MPI_Recv(local_x, local_cols, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    
    /* Локальное умножение */
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < local_cols; j++) {
            local_partial[i] += local_A[i * local_cols + j] * local_x[j];
        }
    }
    
    /* Сборка результатов (суммирование частичных результатов) */
    MPI_Reduce(local_partial, y, n, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    
    free(local_A);
    free(local_x);
    free(local_partial);
}

/* Алгоритм: Разбиение по блокам (2D разбиение) */
void algorithm_blocks(int rank, int size, int n, double *A, double *x, double *y) {
    /* Вычисляем размеры прямоугольной сетки процессов */
    int grid_rows, grid_cols;
    
    if (size == 1) {
        grid_rows = 1;
        grid_cols = 1;
    } else {
        /* Ищем оптимальное прямоугольное разбиение, максимально близкое к квадрату */
        grid_rows = (int)sqrt((double)size);
        grid_cols = (size + grid_rows - 1) / grid_rows;  /* Округление вверх */
        
        /* Пробуем найти лучшее разбиение, более близкое к квадрату */
        int best_area = grid_rows * grid_cols;
        for (int r = 1; r <= size; r++) {
            int c = (size + r - 1) / r;  /* Минимальное число столбцов для r строк */
            int area = r * c;
            if (area >= size && area < best_area) {
                /* Нашли лучшее разбиение - более близкое к квадрату */
                grid_rows = r;
                grid_cols = c;
                best_area = area;
            }
        }
    }
    
    int grid_row = rank / grid_cols;
    int grid_col = rank % grid_cols;
    
    /* Проверяем, что процесс входит в сетку */
    if (rank >= grid_rows * grid_cols) {
        /* Процесс не участвует в вычислениях */
        if (rank == 0 && size > grid_rows * grid_cols) {
            fprintf(stderr, "Предупреждение: %d процессов не используются (используется сетка %dx%d)\n",
                    size - grid_rows * grid_cols, grid_rows, grid_cols);
        }
        return;
    }
    
    int rows_per_proc = n / grid_rows;
    int cols_per_proc = n / grid_cols;
    int row_remainder = n % grid_rows;
    int col_remainder = n % grid_cols;
    
    int local_rows = rows_per_proc + (grid_row < row_remainder ? 1 : 0);
    int local_cols = cols_per_proc + (grid_col < col_remainder ? 1 : 0);
    
    /* Выделение памяти */
    double *local_A = (double *)malloc(local_rows * local_cols * sizeof(double));
    double *local_x = (double *)malloc(local_cols * sizeof(double));
    double *local_y = (double *)calloc(local_rows, sizeof(double));
    
    /* Распределение блоков матрицы */
    if (rank == 0) {
        for (int proc = 0; proc < grid_rows * grid_cols && proc < size; proc++) {
            int proc_row = proc / grid_cols;
            int proc_col = proc % grid_cols;
            
            int proc_rows = rows_per_proc + (proc_row < row_remainder ? 1 : 0);
            int proc_cols = cols_per_proc + (proc_col < col_remainder ? 1 : 0);
            int proc_row_offset = proc_row * rows_per_proc + (proc_row < row_remainder ? proc_row : row_remainder);
            int proc_col_offset = proc_col * cols_per_proc + (proc_col < col_remainder ? proc_col : col_remainder);
            
            double *proc_A = (double *)malloc(proc_rows * proc_cols * sizeof(double));
            for (int i = 0; i < proc_rows; i++) {
                for (int j = 0; j < proc_cols; j++) {
                    proc_A[i * proc_cols + j] = A[(proc_row_offset + i) * n + (proc_col_offset + j)];
                }
            }
            
            if (proc != 0) {
                MPI_Send(proc_A, proc_rows * proc_cols, MPI_DOUBLE, proc, 0, MPI_COMM_WORLD);
            } else {
                for (int i = 0; i < local_rows; i++) {
                    for (int j = 0; j < local_cols; j++) {
                        local_A[i * local_cols + j] = proc_A[i * local_cols + j];
                    }
                }
            }
            free(proc_A);
        }
    } else if (rank < grid_rows * grid_cols && rank < size) {
        MPI_Recv(local_A, local_rows * local_cols, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    
    /* Распределение вектора x по столбцам */
    if (rank == 0) {
        for (int proc = 0; proc < grid_rows * grid_cols && proc < size; proc++) {
            int proc_col = proc % grid_cols;
            int proc_cols = cols_per_proc + (proc_col < col_remainder ? 1 : 0);
            int proc_col_offset = proc_col * cols_per_proc + (proc_col < col_remainder ? proc_col : col_remainder);
            
            double *proc_x = (double *)malloc(proc_cols * sizeof(double));
            for (int i = 0; i < proc_cols; i++) {
                proc_x[i] = x[proc_col_offset + i];
            }
            
            if (proc != 0 && proc < grid_rows * grid_cols && proc < size) {
                MPI_Send(proc_x, proc_cols, MPI_DOUBLE, proc, 1, MPI_COMM_WORLD);
            } else if (proc == 0) {
                for (int i = 0; i < local_cols; i++) {
                    local_x[i] = proc_x[i];
                }
            }
            free(proc_x);
        }
    } else if (rank < grid_rows * grid_cols && rank < size) {
        MPI_Recv(local_x, local_cols, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    
    /* Локальное умножение */
    if (rank < grid_rows * grid_cols && rank < size) {
        for (int i = 0; i < local_rows; i++) {
            local_y[i] = 0.0;
            for (int j = 0; j < local_cols; j++) {
                local_y[i] += local_A[i * local_cols + j] * local_x[j];
            }
        }
    }
    
    /* Сборка результатов: процессы в одном ряду суммируют результаты по столбцам */
    /* Создаем коммуникатор для каждого ряда процессов */
    MPI_Comm row_comm;
    int color = (rank < grid_rows * grid_cols && rank < size) ? grid_row : MPI_UNDEFINED;
    int key = grid_col;
    MPI_Comm_split(MPI_COMM_WORLD, color, key, &row_comm);
    
    /* Процессы в каждом ряду суммируют свои частичные результаты */
    if (rank < grid_rows * grid_cols && rank < size) {
        double *row_sum = (double *)calloc(local_rows, sizeof(double));
        
        /* Суммируем результаты от всех процессов в ряду */
        if (row_comm != MPI_COMM_NULL) {
            /* Используем MPI_Reduce для суммирования по рядам */
            MPI_Reduce(local_y, row_sum, local_rows, MPI_DOUBLE, MPI_SUM, 0, row_comm);
            
            if (grid_col == 0) {
                /* Процесс в первом столбце ряда имеет финальный результат ряда */
                for (int i = 0; i < local_rows; i++) {
                    local_y[i] = row_sum[i];
                }
            }
        }
        free(row_sum);
    }
    
    if (row_comm != MPI_COMM_NULL) {
        MPI_Comm_free(&row_comm);
    }
    
    /* Финальная сборка на процессе 0 от всех рядов */
    if (rank == 0) {
        /* Инициализируем результат */
        for (int i = 0; i < n; i++) {
            y[i] = 0.0;
        }
        
        /* Процесс 0 уже имеет свой результат */
        for (int i = 0; i < local_rows; i++) {
            int row_offset = grid_row * rows_per_proc + (grid_row < row_remainder ? grid_row : row_remainder);
            y[row_offset + i] = local_y[i];
        }
        
        /* Собираем результаты от других рядов */
        for (int proc_row = 0; proc_row < grid_rows; proc_row++) {
            if (proc_row == grid_row) continue;  /* Уже обработали */
            
            int proc = proc_row * grid_cols;  /* Процесс в первом столбце ряда */
            if (proc >= grid_rows * grid_cols || proc >= size) break;
            
            int proc_rows = rows_per_proc + (proc_row < row_remainder ? 1 : 0);
            int proc_row_offset = proc_row * rows_per_proc + (proc_row < row_remainder ? proc_row : row_remainder);
            
            double *proc_y = (double *)malloc(proc_rows * sizeof(double));
            MPI_Recv(proc_y, proc_rows, MPI_DOUBLE, proc, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            
            for (int i = 0; i < proc_rows; i++) {
                y[proc_row_offset + i] = proc_y[i];
            }
            free(proc_y);
        }
    } else if (rank < grid_rows * grid_cols && rank < size && grid_col == 0) {
        /* Процессы в первом столбце каждого ряда отправляют результаты процессу 0 */
        if (rank != 0) {
            MPI_Send(local_y, local_rows, MPI_DOUBLE, 0, 2, MPI_COMM_WORLD);
        }
    }
    
    /* Освобождение памяти */
    if (rank < grid_rows * grid_cols && rank < size) {
        free(local_A);
        free(local_x);
        free(local_y);
    }
}

