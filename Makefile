CC      := gcc
MPICC   := mpicc
CFLAGS  ?= -O3 -std=c11 -Wall -Wextra
LDFLAGS ?=
# Для локальной сборки можно включить -march=native, но на кластере
# лучше собирать на том же типе узла, где будет запуск.
ARCH    ?=

BIN     := bin
SRC     := src

.PHONY: all clean serial pthreads openmp mpi

all: serial pthreads openmp mpi

$(BIN):
	mkdir -p $(BIN)

serial: $(BIN)/nqueens_serial
pthreads: $(BIN)/nqueens_pthreads
openmp: $(BIN)/nqueens_openmp
mpi: $(BIN)/nqueens_mpi

$(BIN)/nqueens_serial: $(SRC)/nqueens_serial.c $(SRC)/nqueens.h | $(BIN)
	$(CC) $(CFLAGS) $(ARCH) $< -o $@ $(LDFLAGS)

$(BIN)/nqueens_pthreads: $(SRC)/nqueens_pthreads.c $(SRC)/nqueens.h | $(BIN)
	$(CC) $(CFLAGS) $(ARCH) -pthread $< -o $@ $(LDFLAGS)

$(BIN)/nqueens_openmp: $(SRC)/nqueens_openmp.c $(SRC)/nqueens.h | $(BIN)
	$(CC) $(CFLAGS) $(ARCH) -fopenmp $< -o $@ $(LDFLAGS)

$(BIN)/nqueens_mpi: $(SRC)/nqueens_mpi.c $(SRC)/nqueens.h | $(BIN)
	$(MPICC) $(CFLAGS) $(ARCH) $< -o $@ $(LDFLAGS)

clean:
	rm -rf $(BIN)
