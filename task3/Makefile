CC = mpicc
CFLAGS = -std=c99 -Wall -O2
TARGETS = matrix_mult test_cannon

all: matrix_mult test_cannon

matrix_mult: matrix_mult.c common.c cannon.c matrix_mult.h
	$(CC) $(CFLAGS) -o matrix_mult matrix_mult.c common.c cannon.c -lm

test_cannon: test_cannon.c common.c cannon.c matrix_mult.h
	$(CC) $(CFLAGS) -o test_cannon test_cannon.c common.c cannon.c -lm

clean:
	rm -f matrix_mult test_cannon

test: test_cannon
	mpirun --oversubscribe -np 4 ./test_cannon

test-run: matrix_mult
	mpirun --oversubscribe -np 4 ./matrix_mult 100

.PHONY: all clean test test-run

