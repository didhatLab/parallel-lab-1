CC = mpicc
CFLAGS = -std=c99 -Wall -O2
TARGETS = matrix_vector_rows matrix_vector_columns matrix_vector_blocks test_algorithms
SOURCES_ROWS = matrix_vector_rows.c
SOURCES_COLUMNS = matrix_vector_columns.c
SOURCES_BLOCKS = matrix_vector_blocks.c
SOURCES_TEST = test_algorithms.c

all: matrix_vector_rows matrix_vector_columns matrix_vector_blocks test_algorithms

matrix_vector_rows: $(SOURCES_ROWS) common.c algorithms.c matrix_vector.h
	$(CC) $(CFLAGS) -o matrix_vector_rows $(SOURCES_ROWS) common.c algorithms.c -lm

matrix_vector_columns: $(SOURCES_COLUMNS) common.c algorithms.c matrix_vector.h
	$(CC) $(CFLAGS) -o matrix_vector_columns $(SOURCES_COLUMNS) common.c algorithms.c -lm

matrix_vector_blocks: $(SOURCES_BLOCKS) common.c algorithms.c matrix_vector.h
	$(CC) $(CFLAGS) -o matrix_vector_blocks $(SOURCES_BLOCKS) common.c algorithms.c -lm

test_algorithms: test_algorithms.c common.c algorithms.c matrix_vector.h
	$(CC) $(CFLAGS) -o test_algorithms test_algorithms.c common.c algorithms.c -lm

clean:
	rm -f matrix_vector_rows matrix_vector_columns matrix_vector_blocks test_algorithms

test: test_algorithms
	mpirun --oversubscribe -np 4 ./test_algorithms

test-rows: matrix_vector_rows
	mpirun --oversubscribe -np 4 ./matrix_vector_rows 1000

test-columns: matrix_vector_columns
	mpirun --oversubscribe -np 4 ./matrix_vector_columns 1000

test-blocks: matrix_vector_blocks
	mpirun --oversubscribe -np 4 ./matrix_vector_blocks 1000

.PHONY: all clean test-rows test-columns test-blocks

