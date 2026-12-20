CC         := gcc
CC_FLAGS   ?= -std=c99 -Wall -Wextra -pedantic -Wundef -Wconversion -Ofast
SRC_DIR    := src
TST_DIR    := test
BUILD_DIR  := build
BIN_NAME   := rs
TESTS      := $(addprefix $(BUILD_DIR)/,sec8_test sec16_test sec32_test dec8_test dec16_test dec32_test random_test)
SAMPLES    ?= 1000000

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

# Monte Carlo decoder statistics vs. exact MDS theory, SAMPLES = max samples per row
stats: $(BUILD_DIR)/random_test ## Calculate statistics
	./$(BUILD_DIR)/random_test $(SAMPLES) > $(BUILD_DIR)/stats.csv
	python3 scripts/rs_stats.py $(BUILD_DIR)/stats.csv STATISTICS.md

clean: ## Clean up build artifacts etc.
	rm -rf $(BUILD_DIR)/*
	rm -f $(BIN_NAME)


