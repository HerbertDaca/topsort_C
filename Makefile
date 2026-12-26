CC ?= cc
PYTHON ?= python3
CPPFLAGS ?= -Iinclude
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
SANFLAGS = -std=c11 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie
BUILD = build
WRAP = -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
ASAN_OPTIONS ?= detect_leaks=1:halt_on_error=1

.PHONY: all test sanitize benchmark chart clean
all: $(BUILD)/topsort

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/topsort: src/cli.c src/topsort.c include/topsort.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/cli.c src/topsort.c -o $@

$(BUILD)/test_topsort: tests/test_topsort.c src/topsort.c include/topsort.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_topsort.c src/topsort.c -o $@

$(BUILD)/test_allocations: tests/test_allocations.c src/topsort.c include/topsort.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_allocations.c src/topsort.c $(WRAP) -o $@

test: $(BUILD)/topsort $(BUILD)/test_topsort $(BUILD)/test_allocations
	./$(BUILD)/test_topsort
	./$(BUILD)/test_allocations
	$(PYTHON) tests/test_cli.py ./$(BUILD)/topsort

$(BUILD)/test_sanitize: tests/test_topsort.c src/topsort.c include/topsort.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(SANFLAGS) tests/test_topsort.c src/topsort.c -o $@

$(BUILD)/topsort_sanitize: src/cli.c src/topsort.c include/topsort.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(SANFLAGS) src/cli.c src/topsort.c -o $@

sanitize: $(BUILD)/test_sanitize $(BUILD)/topsort_sanitize
	ASAN_OPTIONS="$(ASAN_OPTIONS)" UBSAN_OPTIONS=halt_on_error=1 ./$(BUILD)/test_sanitize
	ASAN_OPTIONS="$(ASAN_OPTIONS)" UBSAN_OPTIONS=halt_on_error=1 $(PYTHON) tests/test_cli.py ./$(BUILD)/topsort_sanitize

$(BUILD)/benchmark: benchmark/benchmark.c src/topsort.c include/topsort.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) benchmark/benchmark.c src/topsort.c -o $@

benchmark: $(BUILD)/benchmark
	mkdir -p results
	./$(BUILD)/benchmark > results/benchmark_runs.csv
	$(PYTHON) benchmark/summarize.py
	CC="$(CC)" CFLAGS="$(CFLAGS)" $(PYTHON) benchmark/manifest.py

chart:
	$(PYTHON) benchmark/plot.py

clean:
	rm -rf $(BUILD)
