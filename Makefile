CC ?= gcc
OPT ?= -O2
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic $(OPT) -Iinclude

ENGINE_SRC = src/math_util.c src/roster.c src/lists.c src/support.c src/scenario.c src/physics.c src/telemetry.c src/career.c
SRC = src/main.c src/hud.c $(ENGINE_SRC)

all: umabelli

umabelli: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o umabelli

debug:
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -g -O0 -Iinclude $(SRC) -o umabelli

asan:
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude tests/test_engine.c src/hud.c $(ENGINE_SRC) -o test_engine_asan
	ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 ./test_engine_asan

test:
	$(CC) $(CFLAGS) tests/test_engine.c src/hud.c $(ENGINE_SRC) -o test_engine
	./test_engine

amalgamate:
	python3 scripts/amalgamate.py

clean:
	rm -f umabelli umabelli.exe test_engine test_engine.exe test_engine_asan
	rm -rf dist build

.PHONY: all debug asan test amalgamate clean
