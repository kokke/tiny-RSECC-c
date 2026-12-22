CC         := gcc
CC_FLAGS   ?= -std=c99 -Wall -Wextra -pedantic -Wundef -Wconversion -Ofast
SRC_DIR    := src
TST_DIR    := test
BUILD_DIR  := build
BIN_NAME   := rs
TESTS      := $(addprefix $(BUILD_DIR)/,sec8_test sec16_test sec32_test dec8_test dec16_test dec32_test random_test)
SAMPLES    ?= 10000000          # how many samples to use for 'make stats'
JOBS       ?= $(shell nproc)    # degree of parallelism
SEED       ?= $(shell date +%s)
BUDGET     ?= 2000000000        # how many bytes do we cap the testing at (to avoid running for hours)

ifndef VERBOSE
.SILENT:
endif

.PHONY: all test stats clean help

help:
	@awk 'BEGIN {FS = ":.*?## "} /^[a-zA-Z_-]+:.*?## / {printf "$(COLOUR_BLUE)%-30s$(END_COLOUR) %s\n", $$1, $$2}' $(MAKEFILE_LIST)

all: $(BUILD_DIR)/rs_ecc.o ## Build everything
	$(CC) $(CC_FLAGS) $(SRC_DIR)/main.c $(SRC_DIR)/rs_ecc.c -o $(BIN_NAME)
	./$(BIN_NAME)

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/rs_ecc.o: $(SRC_DIR)/rs_ecc.c $(SRC_DIR)/rs_ecc.h | $(BUILD_DIR)
	$(CC) $(CC_FLAGS) -I$(SRC_DIR) -c -o $@ $<

$(BUILD_DIR)/%_test: $(TST_DIR)/%_test.c $(BUILD_DIR)/rs_ecc.o | $(BUILD_DIR)
	$(CC) $(CC_FLAGS) -I$(SRC_DIR) -o $@ $^

test: $(TESTS) ## Run tests
	for t in $(TESTS); do echo "Running $$t"; ./$$t || exit 1; done
	echo "All tests passed."

# Monte Carlo decoder statistics vs. exact MDS theory
#  SAMPLES = max samples per row, split over JOBS processes with seeds SEED..SEED+JOBS-1
#  BUDGET = max bytes decoded per row (caps samples for long payloads), 0 = no cap
stats: $(BUILD_DIR)/random_test ## Calculate statistics
	rm -f $(BUILD_DIR)/stats_*.csv
	# We crunch the numbers in parallel, each process outputting to its own CSV file
	# We use the PID of each process to wait for them all to finish before continuing
	# Once finished crunching the numbers, we pass the resulting CSV-files to the Python script
	# The first is special: it prints out the progress ('0.1% done' etc.)
	pids=""; i=0; while [ $$i -lt $(JOBS) ]; do \
	  # arguments passed:        NSAMPLES   SEED              NJOBS   BUDGET    FIRST?
	  ./$(BUILD_DIR)/random_test $(SAMPLES) $$(($(SEED) + i)) $(JOBS) $(BUDGET) $$((i == 0)) > $(BUILD_DIR)/stats_$$i.csv & pids="$$pids $$!"; i=$$((i + 1)); \
	done; \
	# Wait for all spawned procs to finish before proceeding
	fail=0; for p in $$pids; do wait $$p || fail=1; done; exit $$fail
	# Combine CSV files into a single file
	head -n1 $(BUILD_DIR)/stats_0.csv > $(BUILD_DIR)/stats.csv
	tail -qn +2 $(BUILD_DIR)/stats_*.csv >> $(BUILD_DIR)/stats.csv
	# Build Markdown-table etc. and output to STATISTICS.md
	python3 scripts/rs_stats.py $(BUILD_DIR)/stats.csv STATISTICS.md

clean: ## Clean up build artifacts etc.
	rm -rf $(BUILD_DIR)/*
	rm -f $(BIN_NAME)


