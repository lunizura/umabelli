CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude
SRC = src/main.c src/math_util.c src/roster.c src/lists.c src/physics.c src/career.c src/hud.c src/telemetry.c

all: umabelli

umabelli: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o umabelli

test:
	$(CC) $(CFLAGS) tests/test_engine.c src/math_util.c src/roster.c src/lists.c src/physics.c src/telemetry.c -o test_engine
	./test_engine

clean:
	rm -f umabelli umabelli.exe test_engine test_engine.exe
