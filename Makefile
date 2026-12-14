# Makefile - Persona C
# Uso:  make            -> compila main, tests y bench
#       make run        -> abre el menu de comandos (main)
#       make test       -> compila y corre las pruebas
#       make run-bench  -> compila y corre el benchmark
#       make valgrind   -> pruebas bajo valgrind (solo Linux/WSL)
#       make clean      -> borra los ejecutables

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -g
SRC     = disk.c fs.c
HDR     = disk.h fs.h

all: main tests bench

main: main.c $(SRC) $(HDR)
	$(CC) $(CFLAGS) main.c $(SRC) -o main

tests: tests.c $(SRC) $(HDR)
	$(CC) $(CFLAGS) tests.c $(SRC) -o tests

bench: bench.c $(SRC) $(HDR)
	$(CC) -std=c11 -O2 -Wall -Wextra -pedantic bench.c $(SRC) -o bench

run: main
	./main

test: tests
	./tests

run-bench: bench
	./bench

valgrind: tests main
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./tests
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./main < demo.txt

clean:
	rm -f main tests bench main.exe tests.exe bench.exe

.PHONY: all run test run-bench valgrind clean
