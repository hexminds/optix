// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>
#include <stdlib.h>
#include <string.h>

static int alloc_count = 0;
static int free_count = 0;
static size_t alloc_bytes = 0;

static void *counting_alloc(size_t size, void *data) {
    (void)data;
    alloc_count++;
    alloc_bytes += size;
    return malloc(size);
}

static void counting_free(void *ptr, void *data) {
    (void)data;
    if (ptr) {
        free_count++;
        free(ptr);
    }
}

static void test_default_allocator(void **state) {
    (void)state;
    const optix_allocator *a = optix_default_allocator();
    assert_non_null(a);
    assert_non_null(a->alloc);
    assert_non_null(a->free);
}

static void test_custom_allocator_called(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    alloc_count = 0;
    free_count = 0;
    static optix_allocator alloc = {0};
    alloc.alloc = counting_alloc;
    alloc.free = counting_free;
    alloc.user_data = NULL;
    optix_set_default_allocator(&alloc);

    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    optix_result_free(r);
    optix_free(p);

    /* Restore original allocator */
    optix_set_default_allocator(&original);
}

static void test_result_values_are_right_sized(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    static optix_allocator counting = {counting_alloc, counting_free, NULL};
    optix_set_default_allocator(&counting);

    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_add_option(p, 0, "one", OPTIX_NARGS_1, OPTIX_TYPE_STRING, NULL,
                     "one");
    optix_add_option(p, 0, "two", OPTIX_NARGS_1, OPTIX_TYPE_STRING, NULL,
                     "two");

    alloc_count = 0;
    alloc_bytes = 0;
    const char *argv[] = {"prog", "--one", "a"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    /* A fixed 16-slot optix_value array alone is 1024 bytes. */
    assert_true(alloc_bytes < 512);

    optix_result_free(r);
    optix_free(p);
    optix_set_default_allocator(&original);
}

static void test_long_option_name_is_not_duplicated(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    static optix_allocator counting = {counting_alloc, counting_free, NULL};
    optix_set_default_allocator(&counting);

    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_add_option(p, 0, "one", OPTIX_NARGS_1, OPTIX_TYPE_STRING, NULL,
                     "one");
    optix_add_option(p, 0, "two", OPTIX_NARGS_1, OPTIX_TYPE_STRING, NULL,
                     "two");

    alloc_count = 0;
    alloc_bytes = 0;
    const char *argv[] = {"prog", "--one", "a", "--two", "b"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("a", optix_get_string(r, "one"));
    assert_string_equal("b", optix_get_string(r, "two"));
    /* result + values + one key/value pair per option; no name copy. */
    assert_true(alloc_count <= 6);

    optix_result_free(r);
    optix_free(p);
    optix_set_default_allocator(&original);
}

static int allocator_a_allocs = 0;
static int allocator_b_allocs = 0;

static void *allocator_a_alloc(size_t size, void *data) {
    (void)data;
    allocator_a_allocs++;
    return malloc(size);
}

static void allocator_a_free(void *ptr, void *data) {
    (void)data;
    free(ptr);
}

static void *allocator_b_alloc(size_t size, void *data) {
    (void)data;
    allocator_b_allocs++;
    return malloc(size);
}

static void allocator_b_free(void *ptr, void *data) {
    (void)data;
    free(ptr);
}

static void test_existing_parser_keeps_allocator(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    optix_allocator a = {allocator_a_alloc, allocator_a_free, NULL};
    optix_allocator b = {allocator_b_alloc, allocator_b_free, NULL};

    allocator_a_allocs = 0;
    allocator_b_allocs = 0;

    optix_set_default_allocator(&a);
    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    assert_true(allocator_a_allocs > 0);
    assert_int_equal(0, allocator_b_allocs);

    optix_set_default_allocator(&b);
    const char *argv[] = {"prog", "-o", "value"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, allocator_b_allocs);

    optix_result_free(r);
    optix_free(p);

    optix_set_default_allocator(&original);
}

static void test_result_outlives_parser(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");

    const char *argv[] = {"prog", "-o", "value"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));

    optix_free(p);
    assert_string_equal("value", optix_get_string(r, "output"));
    optix_result_free(r);
}

static void test_alloc_and_free_directly(void **state) {
    (void)state;
    void *ptr = optix_alloc(64);
    assert_non_null(ptr);
    optix_mem_free(ptr);
}

static void test_alloc_zero(void **state) {
    (void)state;
    void *ptr = optix_alloc(0);
    /* Behavior is implementation-defined; just ensure no crash */
    optix_mem_free(ptr);
}

static void test_free_null_direct(void **state) {
    (void)state;
    optix_mem_free(NULL);
}

static void test_restore_default_allocator(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();

    optix_allocator custom = {counting_alloc, counting_free, NULL};
    optix_set_default_allocator(&custom);

    const optix_allocator *after_custom = optix_default_allocator();
    assert_non_null(after_custom);

    /* Restore */
    optix_set_default_allocator(&original);
    const optix_allocator *restored = optix_default_allocator();
    assert_non_null(restored);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_default_allocator),
        cmocka_unit_test(test_custom_allocator_called),
        cmocka_unit_test(test_existing_parser_keeps_allocator),
        cmocka_unit_test(test_result_values_are_right_sized),
        cmocka_unit_test(test_long_option_name_is_not_duplicated),
        cmocka_unit_test(test_result_outlives_parser),
        cmocka_unit_test(test_alloc_and_free_directly),
        cmocka_unit_test(test_alloc_zero),
        cmocka_unit_test(test_free_null_direct),
        cmocka_unit_test(test_restore_default_allocator),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
