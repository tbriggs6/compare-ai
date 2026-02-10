# Makefile for sensor unit tests
# Builds standalone test executables for sensor drivers

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -O2
LDFLAGS = -lm

# Source directories
TESTS_DIR = .
SENSORS_DIR = ../../modules/sensors

# Test executables
TESTS = test_ms5637 test_si7210 test_si7020 test_analog

# Default target
all: $(TESTS)

# MS5637 test
test_ms5637: test_ms5637.c test_utils.h sensor_mocks.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# SI7210 test
test_si7210: test_si7210.c test_utils.h sensor_mocks.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# SI7020 test
test_si7020: test_si7020.c test_utils.h sensor_mocks.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Analog test
test_analog: test_analog.c test_utils.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Run all tests
run: all
	@echo "Running all sensor tests..."
	@for test in $(TESTS); do \
		echo "\n=== Running $$test ==="; \
		./$$test || exit 1; \
	done
	@echo "\n=== All tests passed ==="

# Run with verbose output
run_verbose: all
	@for test in $(TESTS); do \
		./$$test -v; \
	done

# Clean build artifacts
clean:
	rm -f $(TESTS) *.o core *.core

# Help target
help:
	@echo "Sensor Unit Test Makefile"
	@echo "Usage:"
	@echo "  make          - Build all tests"
	@echo "  make run      - Build and run all tests"
	@echo "  make clean    - Remove build artifacts"
	@echo "  make help     - Show this help message"
	@echo ""
	@echo "Individual tests:"
	@echo "  make test_ms5637   - Build MS5637 pressure/temp sensor tests"
	@echo "  make test_si7210   - Build SI7210 hall effect sensor tests"
	@echo "  make test_si7020   - Build SI7020 humidity/temp sensor tests"
	@echo "  make test_analog   - Build analog ADC conversion tests"

.PHONY: all run run_verbose clean help
