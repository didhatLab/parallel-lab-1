CC = mpicc
CFLAGS = -std=c99 -Wall -O2
TARGET = monte_carlo_pi
SOURCE = monte_carlo_pi.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	mpirun -np 4 ./$(TARGET) 1000000

.PHONY: all clean run

