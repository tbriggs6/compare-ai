/*
 * test_utils.h
 *
 * Minimal assertion and testing utilities for sensor unit tests
 */

#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Color codes for terminal output */
#define COLOR_GREEN  "\x1b[32m"
#define COLOR_RED    "\x1b[31m"
#define COLOR_YELLOW "\x1b[33m"
#define COLOR_RESET  "\x1b[0m"

/* Test result tracking */
static int test_count = 0;
static int test_passed = 0;
static int test_failed = 0;

/* Test suite context */
typedef struct {
    const char *suite_name;
    int tests_run;
    int tests_passed;
    int tests_failed;
} test_suite_t;

static test_suite_t current_suite = {0};

/* Assertion macros */
#define assert_true(condition, message) \
    do { \
        test_count++; \
        if (condition) { \
            test_passed++; \
            current_suite.tests_passed++; \
            printf(COLOR_GREEN "✓" COLOR_RESET " %s\n", message); \
        } else { \
            test_failed++; \
            current_suite.tests_failed++; \
            printf(COLOR_RED "✗" COLOR_RESET " %s (FAILED)\n", message); \
            printf("  File: %s:%d\n", __FILE__, __LINE__); \
        } \
    } while(0)

#define assert_false(condition, message) assert_true(!(condition), message)

#define assert_equal(actual, expected, message) \
    do { \
        test_count++; \
        if ((actual) == (expected)) { \
            test_passed++; \
            current_suite.tests_passed++; \
            printf(COLOR_GREEN "✓" COLOR_RESET " %s (expected: %d, got: %d)\n", message, (int)(expected), (int)(actual)); \
        } else { \
            test_failed++; \
            current_suite.tests_failed++; \
            printf(COLOR_RED "✗" COLOR_RESET " %s (expected: %d, got: %d)\n", message, (int)(expected), (int)(actual)); \
            printf("  File: %s:%d\n", __FILE__, __LINE__); \
        } \
    } while(0)

#define assert_not_equal(actual, unexpected, message) \
    do { \
        test_count++; \
        if ((actual) != (unexpected)) { \
            test_passed++; \
            current_suite.tests_passed++; \
            printf(COLOR_GREEN "✓" COLOR_RESET " %s\n", message); \
        } else { \
            test_failed++; \
            current_suite.tests_failed++; \
            printf(COLOR_RED "✗" COLOR_RESET " %s (should not be: %d)\n", message, (int)(unexpected)); \
            printf("  File: %s:%d\n", __FILE__, __LINE__); \
        } \
    } while(0)

#define assert_ptr_not_null(ptr, message) assert_true((ptr) != NULL, message)

#define assert_range(actual, min, max, message) \
    do { \
        test_count++; \
        if ((actual) >= (min) && (actual) <= (max)) { \
            test_passed++; \
            current_suite.tests_passed++; \
            printf(COLOR_GREEN "✓" COLOR_RESET " %s (value: %d in range [%d, %d])\n", message, (int)(actual), (int)(min), (int)(max)); \
        } else { \
            test_failed++; \
            current_suite.tests_failed++; \
            printf(COLOR_RED "✗" COLOR_RESET " %s (value: %d NOT in range [%d, %d])\n", message, (int)(actual), (int)(min), (int)(max)); \
            printf("  File: %s:%d\n", __FILE__, __LINE__); \
        } \
    } while(0)

/* Suite management */
static void test_suite_start(const char *name) {
    current_suite.suite_name = name;
    current_suite.tests_run = 0;
    current_suite.tests_passed = 0;
    current_suite.tests_failed = 0;
    printf("\n" COLOR_YELLOW "=== Test Suite: %s ===" COLOR_RESET "\n", name);
}

static void test_suite_end(void) {
    current_suite.tests_run = current_suite.tests_passed + current_suite.tests_failed;
    printf(COLOR_YELLOW "--- Results: %d/%d passed ---" COLOR_RESET "\n\n",
           current_suite.tests_passed, current_suite.tests_run);
}

/* Final report */
static void test_report(void) {
    printf("\n" COLOR_YELLOW "========== FINAL REPORT ==========" COLOR_RESET "\n");
    printf("Total Tests: %d\n", test_count);
    printf(COLOR_GREEN "Passed: %d" COLOR_RESET "\n", test_passed);
    if (test_failed > 0) {
        printf(COLOR_RED "Failed: %d" COLOR_RESET "\n", test_failed);
    }
    int percent = (test_count > 0) ? (100 * test_passed / test_count) : 0;
    printf("Coverage: %d%%\n", percent);
    printf(COLOR_YELLOW "==================================" COLOR_RESET "\n");
    
    if (test_failed > 0) {
        exit(1);
    }
}

#endif /* TEST_UTILS_H */
