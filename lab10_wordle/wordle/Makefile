CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

# все модули, кроме main.o и tests.o
MODULES = utf8.o io.o words.o guess.o game.o stats.o ui.o
# для тестов интерфейс не нужен
TEST_MODULES = utf8.o io.o words.o guess.o game.o stats.o

wordle: main.o $(MODULES)
	$(CC) $(CFLAGS) -o wordle main.o $(MODULES)

tests: tests.o $(TEST_MODULES)
	$(CC) $(CFLAGS) -o tests tests.o $(TEST_MODULES)

main.o: main.c game.h guess.h words.h utf8.h io.h stats.h ui.h
	$(CC) $(CFLAGS) -c main.c -o main.o

utf8.o: utf8.c utf8.h
	$(CC) $(CFLAGS) -c utf8.c -o utf8.o

io.o: io.c io.h
	$(CC) $(CFLAGS) -c io.c -o io.o

words.o: words.c words.h utf8.h io.h
	$(CC) $(CFLAGS) -c words.c -o words.o

guess.o: guess.c guess.h words.h utf8.h
	$(CC) $(CFLAGS) -c guess.c -o guess.o

game.o: game.c game.h guess.h words.h utf8.h
	$(CC) $(CFLAGS) -c game.c -o game.o

stats.o: stats.c stats.h io.h
	$(CC) $(CFLAGS) -c stats.c -o stats.o

ui.o: ui.c ui.h game.h guess.h words.h utf8.h stats.h io.h
	$(CC) $(CFLAGS) -c ui.c -o ui.o

tests.o: tests.c game.h guess.h words.h utf8.h io.h stats.h
	$(CC) $(CFLAGS) -c tests.c -o tests.o

run: wordle
	./wordle

test: tests
	./tests

clean:
	rm -f *.o wordle tests test_*.tmp

.PHONY: run test clean
