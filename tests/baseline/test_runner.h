  
                                                                      
   
#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int _test_failures = 0;
static int _test_count = 0;

#define ASSERT_EQ(a, b) do { \
	_test_count++; \
	if ((a) != (b)) { \
		fprintf(stderr, "FAIL %s:%d: %s == %s failed: %ld != %ld\n", \
			__FILE__, __LINE__, #a, #b, (long)(a), (long)(b)); \
		_test_failures++; \
	} \
} while(0)

#define ASSERT_EQ_U(a, b) do { \
	_test_count++; \
	if ((a) != (b)) { \
		fprintf(stderr, "FAIL %s:%d: %s == %s failed: %lu != %lu\n", \
			__FILE__, __LINE__, #a, #b, (unsigned long)(a), (unsigned long)(b)); \
		_test_failures++; \
	} \
} while(0)

#define ASSERT_TRUE(x) do { \
	_test_count++; \
	if (!(x)) { \
		fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); \
		_test_failures++; \
	} \
} while(0)

#define ASSERT_FALSE(x) do { \
	_test_count++; \
	if (x) { \
		fprintf(stderr, "FAIL %s:%d: !(%s)\n", __FILE__, __LINE__, #x); \
		_test_failures++; \
	} \
} while(0)

#define ASSERT_MEM_EQ(a, b, n) do { \
	_test_count++; \
	if (memcmp((a), (b), (n)) != 0) { \
		fprintf(stderr, "FAIL %s:%d: memcmp(%s, %s, %s)\n", __FILE__, __LINE__, #a, #b, #n); \
		_test_failures++; \
	} \
} while(0)

#define RUN_TEST(f) do { \
	fprintf(stderr, "  [RUN] %s\n", #f); \
	f(); \
} while(0)

static inline int test_runner_result(void) {
	return _test_failures;
}
static inline int test_runner_count(void) {
	return _test_count;
}

#endif                    
