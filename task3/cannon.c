#include "matrix_mult.h"
#include <string.h>

/* Алгоритм Кэннона для параллельного умножения матриц */
void cannon_algorithm(int rank, int size, int n, double *A, double *B, double *C) {
    /* Определяем размер сетки (ближайший квадрат) */
    int grid_size = (int)sqrt((double)size);
    
    /* Если количество процессов не является полным квадратом, используем только grid_size*grid_size процессов */
    int active_procs = grid_size * grid_size;
    
    if (rank >= active_procs) {
        /* Процесс не участвует в вычислениях */
        return;
    }
    
    /* Определяем координаты процесса в сетке */
    int grid_row = rank / grid_size;
    int grid_col = rank % grid_size;
    
    /* Размер блока для каждого процесса */
    int block_size = n / grid_size;
    int remainder = n % grid_size;
    
    /* Размер локального блока (с учетом остатка) */
    /* Для A: block[grid_row, grid_col] имеет размер (local_rows x local_A_cols) */
    /* Для B: block[grid_row, grid_col] имеет размер (local_B_rows x local_cols) */
    /* Для C: block[grid_row, grid_col] имеет размер (local_rows x local_cols) */
    int local_rows = block_size + (grid_row < remainder ? 1 : 0);
    int local_cols = block_size + (grid_col < remainder ? 1 : 0);
    
    /* Максимальные размеры для блоков в строке и столбце (для циклических сдвигов) */
    int max_A_cols = block_size + (remainder > 0 ? 1 : 0);  /* Максимум в строке */
    int max_B_rows = block_size + (remainder > 0 ? 1 : 0);  /* Максимум в столбце */
    
    /* Выделение памяти для локальных блоков */
    /* Для A: размер зависит от grid_col (столбец определяет количество столбцов в блоке) */
    int local_A_cols = block_size + (grid_col < remainder ? 1 : 0);
    /* Для B: размер зависит от grid_row (строка определяет количество строк в блоке) */
    int local_B_rows = block_size + (grid_row < remainder ? 1 : 0);
    
    /* Используем максимальные размеры для буферов при сдвигах */
    double *local_A = (double *)malloc(local_rows * max_A_cols * sizeof(double));
    double *local_B = (double *)malloc(max_B_rows * local_cols * sizeof(double));
    double *local_C = (double *)calloc(local_rows * local_cols, sizeof(double));
    
    /* Буферы для циклических сдвигов (также с максимальными размерами) */
    double *temp_A = (double *)malloc(local_rows * max_A_cols * sizeof(double));
    double *temp_B = (double *)malloc(max_B_rows * local_cols * sizeof(double));
    
    /* Распределение начальных блоков матриц */
    if (rank == 0) {
        /* Распределяем матрицу A */
        for (int proc = 0; proc < active_procs; proc++) {
            int proc_row = proc / grid_size;
            int proc_col = proc % grid_size;
            
            int proc_rows = block_size + (proc_row < remainder ? 1 : 0);
            int proc_cols = block_size + (proc_col < remainder ? 1 : 0);
            int row_offset = proc_row * block_size + (proc_row < remainder ? proc_row : remainder);
            int col_offset = proc_col * block_size + (proc_col < remainder ? proc_col : remainder);
            
            double *proc_block = (double *)malloc(proc_rows * proc_cols * sizeof(double));
            
            for (int i = 0; i < proc_rows; i++) {
                for (int j = 0; j < proc_cols; j++) {
                    proc_block[i * proc_cols + j] = A[(row_offset + i) * n + (col_offset + j)];
                }
            }
            
            /* Копируем в буфер с максимальными размерами, оставляя хвост нулевым */
            if (proc == 0) {
                memset(local_A, 0, local_rows * max_A_cols * sizeof(double));
                for (int i = 0; i < proc_rows; i++) {
                    for (int j = 0; j < proc_cols; j++) {
                        local_A[i * max_A_cols + j] = proc_block[i * proc_cols + j];
                    }
                }
            } else {
                MPI_Send(proc_block, proc_rows * proc_cols, MPI_DOUBLE, proc, 0, MPI_COMM_WORLD);
            }
            free(proc_block);
        }
        
        /* Распределяем матрицу B */
        for (int proc = 0; proc < active_procs; proc++) {
            int proc_row = proc / grid_size;
            int proc_col = proc % grid_size;
            
            int proc_rows = block_size + (proc_row < remainder ? 1 : 0);
            int proc_cols = block_size + (proc_col < remainder ? 1 : 0);
            int row_offset = proc_row * block_size + (proc_row < remainder ? proc_row : remainder);
            int col_offset = proc_col * block_size + (proc_col < remainder ? proc_col : remainder);
            
            double *proc_block = (double *)malloc(proc_rows * proc_cols * sizeof(double));
            
            for (int i = 0; i < proc_rows; i++) {
                for (int j = 0; j < proc_cols; j++) {
                    proc_block[i * proc_cols + j] = B[(row_offset + i) * n + (col_offset + j)];
                }
            }
            
            if (proc == 0) {
                memcpy(local_B, proc_block, proc_rows * proc_cols * sizeof(double));
            } else {
                MPI_Send(proc_block, proc_rows * proc_cols, MPI_DOUBLE, proc, 1, MPI_COMM_WORLD);
            }
            free(proc_block);
        }
    } else if (rank < active_procs) {
        /* Получаем блоки в временные буферы, затем копируем в правильные места */
        double *recv_A = (double *)malloc(local_rows * local_A_cols * sizeof(double));
        double *recv_B = (double *)malloc(local_B_rows * local_cols * sizeof(double));
        
        MPI_Recv(recv_A, local_rows * local_A_cols, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(recv_B, local_B_rows * local_cols, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        
        /* Копируем в буферы с максимальными размерами */
        memset(local_A, 0, local_rows * max_A_cols * sizeof(double));
        memset(local_B, 0, max_B_rows * local_cols * sizeof(double));
        
        for (int i = 0; i < local_rows; i++) {
            for (int j = 0; j < local_A_cols; j++) {
                local_A[i * max_A_cols + j] = recv_A[i * local_A_cols + j];
            }
        }
        for (int i = 0; i < local_B_rows; i++) {
            for (int j = 0; j < local_cols; j++) {
                local_B[i * local_cols + j] = recv_B[i * local_cols + j];
            }
        }
        
        free(recv_A);
        free(recv_B);
    }
    
    /* Создаем коммуникаторы для строк и столбцов */
    MPI_Comm row_comm, col_comm;
    int color_row = grid_row;  /* Все процессы в одной строке имеют одинаковый цвет */
    int key_row = grid_col;    /* Ключ для упорядочивания внутри строки */
    MPI_Comm_split(MPI_COMM_WORLD, color_row, key_row, &row_comm);
    
    int color_col = grid_col;  /* Все процессы в одном столбце имеют одинаковый цвет */
    int key_col = grid_row;    /* Ключ для упорядочивания внутри столбца */
    MPI_Comm_split(MPI_COMM_WORLD, color_col, key_col, &col_comm);
    
    /* Получаем локальные ранги в коммуникаторах */
    int row_rank, row_size;
    int col_rank, col_size;
    MPI_Comm_rank(row_comm, &row_rank);
    MPI_Comm_size(row_comm, &row_size);
    MPI_Comm_rank(col_comm, &col_rank);
    MPI_Comm_size(col_comm, &col_size);
    
    /* Начальное выравнивание (skewing) */
    /* Сдвигаем блоки A влево на grid_row позиций в каждой строке */
    int left_shift = grid_row;
    for (int shift = 0; shift < left_shift; shift++) {
        int left_neighbor = (row_rank - 1 + row_size) % row_size;
        int right_neighbor = (row_rank + 1) % row_size;
        
        MPI_Sendrecv(local_A, local_rows * max_A_cols, MPI_DOUBLE, left_neighbor, 0,
                    temp_A, local_rows * max_A_cols, MPI_DOUBLE, right_neighbor, 0,
                    row_comm, MPI_STATUS_IGNORE);
        
        double *swap = local_A;
        local_A = temp_A;
        temp_A = swap;
    }
    
    /* Сдвигаем блоки B вверх на grid_col позиций в каждом столбце */
    int up_shift = grid_col;
    for (int shift = 0; shift < up_shift; shift++) {
        int up_neighbor = (col_rank - 1 + col_size) % col_size;
        int down_neighbor = (col_rank + 1) % col_size;
        
        MPI_Sendrecv(local_B, max_B_rows * local_cols, MPI_DOUBLE, up_neighbor, 0,
                    temp_B, max_B_rows * local_cols, MPI_DOUBLE, down_neighbor, 0,
                    col_comm, MPI_STATUS_IGNORE);
        
        double *swap = local_B;
        local_B = temp_B;
        temp_B = swap;
    }
    
    /* Основной цикл умножения */
    for (int iter = 0; iter < grid_size; iter++) {
        /* Локальное умножение: local_C += local_A * local_B */
        /* Используем фактические размеры для умножения */
        int min_k = (local_A_cols < local_B_rows) ? local_A_cols : local_B_rows;
        for (int i = 0; i < local_rows; i++) {
            for (int j = 0; j < local_cols; j++) {
                double sum = 0.0;
                for (int k = 0; k < min_k; k++) {
                    sum += local_A[i * max_A_cols + k] * local_B[k * local_cols + j];
                }
                local_C[i * local_cols + j] += sum;
            }
        }
        
        /* Циклический сдвиг блоков A влево на 1 позицию */
        if (iter < grid_size - 1) {
            int left_neighbor = (row_rank - 1 + row_size) % row_size;
            int right_neighbor = (row_rank + 1) % row_size;
            
            MPI_Sendrecv(local_A, local_rows * max_A_cols, MPI_DOUBLE, left_neighbor, 0,
                        temp_A, local_rows * max_A_cols, MPI_DOUBLE, right_neighbor, 0,
                        row_comm, MPI_STATUS_IGNORE);
            
            double *swap = local_A;
            local_A = temp_A;
            temp_A = swap;
        }
        
        /* Циклический сдвиг блоков B вверх на 1 позицию */
        if (iter < grid_size - 1) {
            int up_neighbor = (col_rank - 1 + col_size) % col_size;
            int down_neighbor = (col_rank + 1) % col_size;
            
            MPI_Sendrecv(local_B, max_B_rows * local_cols, MPI_DOUBLE, up_neighbor, 0,
                        temp_B, max_B_rows * local_cols, MPI_DOUBLE, down_neighbor, 0,
                        col_comm, MPI_STATUS_IGNORE);
            
            double *swap = local_B;
            local_B = temp_B;
            temp_B = swap;
        }
    }
    
    /* Сбор результатов на процесс 0 */
    if (rank == 0) {
        /* Собираем результаты от всех процессов */
        for (int proc = 0; proc < active_procs; proc++) {
            int proc_row = proc / grid_size;
            int proc_col = proc % grid_size;
            
            int proc_rows = block_size + (proc_row < remainder ? 1 : 0);
            int proc_cols = block_size + (proc_col < remainder ? 1 : 0);
            int row_offset = proc_row * block_size + (proc_row < remainder ? proc_row : remainder);
            int col_offset = proc_col * block_size + (proc_col < remainder ? proc_col : remainder);
            
            double *proc_block = (double *)malloc(proc_rows * proc_cols * sizeof(double));
            
            if (proc == 0) {
                memcpy(proc_block, local_C, proc_rows * proc_cols * sizeof(double));
            } else {
                MPI_Recv(proc_block, proc_rows * proc_cols, MPI_DOUBLE, proc, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            }
            
            /* Записываем блок в результирующую матрицу C */
            for (int i = 0; i < proc_rows; i++) {
                for (int j = 0; j < proc_cols; j++) {
                    C[(row_offset + i) * n + (col_offset + j)] = proc_block[i * proc_cols + j];
                }
            }
            
            free(proc_block);
        }
    } else if (rank < active_procs) {
        MPI_Send(local_C, local_rows * local_cols, MPI_DOUBLE, 0, 2, MPI_COMM_WORLD);
    }
    
    /* Освобождение памяти */
    free(local_A);
    free(local_B);
    free(local_C);
    free(temp_A);
    free(temp_B);
    
    MPI_Comm_free(&row_comm);
    MPI_Comm_free(&col_comm);
}

