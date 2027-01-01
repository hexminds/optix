// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>
#include <string.h>

static int callback_invoked = 0;

static void my_callback(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    callback_invoked = 1;
}

static void test_option_set_callback(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_callback(opt, my_callback, NULL);
    const char *argv[] = {"prog", "-v"};
    callback_invoked = 0;
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(1, callback_invoked);
    optix_result_free(r);
    optix_free(p);
}

static void test_short_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', NULL, OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Verbose",
                     "verbose");
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_long_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 0, "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Verbose",
                     "verbose");
    const char *argv[] = {"prog", "--verbose"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_short_option_with_value(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    const char *argv[] = {"prog", "-o", "file.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *val = optix_get_string(r, "output");
    assert_non_null(val);
    assert_string_equal("file.txt", val);
    optix_result_free(r);
    optix_free(p);
}

static void test_long_option_with_value(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    const char *argv[] = {"prog", "--output", "file.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("file.txt", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_long_option_equals_syntax(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    const char *argv[] = {"prog", "--output=file.txt"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("file.txt", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_combined_short_flags(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    optix_add_option(p, 'd', "debug", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Debug",
                     "debug");
    optix_add_option(p, 'f', "force", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Force",
                     "force");
    const char *argv[] = {"prog", "-vdf"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_int_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'c', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count",
                     "count");
    const char *argv[] = {"prog", "-c", "42"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(42, optix_get_int(r, "count"));
    optix_result_free(r);
    optix_free(p);
}

static void test_int_option_long(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'c', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count",
                     "count");
    const char *argv[] = {"prog", "--count", "100"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(100, optix_get_int(r, "count"));
    optix_result_free(r);
    optix_free(p);
}

static void test_negative_int_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "offset", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Offset",
                     "offset");
    const char *argv[] = {"prog", "-o", "-5"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(-5, optix_get_int(r, "offset"));
    optix_result_free(r);
    optix_free(p);
}

static void test_multiple_options(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                     "name");
    optix_add_option(p, 'a', "age", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Age",
                     "age");
    const char *argv[] = {"prog", "-n", "Alice", "-a", "30"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("Alice", optix_get_string(r, "name"));
    assert_int_equal(30, optix_get_int(r, "age"));
    optix_result_free(r);
    optix_free(p);
}

static void test_option_with_default(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_default(opt, "default.txt");
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("default.txt", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_option_override_default(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_default(opt, "default.txt");
    const char *argv[] = {"prog", "-o", "custom.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("custom.txt", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_short_only_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'x', NULL, OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Extra",
                     "x");
    const char *argv[] = {"prog", "-x"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_long_only_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 0, "extra", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Extra",
                     "extra");
    const char *argv[] = {"prog", "--extra", "val"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("val", optix_get_string(r, "extra"));
    optix_result_free(r);
    optix_free(p);
}

static void test_long_flag_rejects_equals_value(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(opt, OPTIX_STORE_TRUE);
    const char *argv[] = {"prog", "--verbose=1"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_ERROR_UNEXPECTED_ARGUMENT,
                     optix_result_error_code(r));
    assert_non_null(optix_result_error(r));
    assert_string_equal("option '--verbose' does not take an argument",
                        optix_result_error(r));
    assert_false(optix_was_given(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_long_flag_rejects_empty_equals(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(opt, OPTIX_STORE_TRUE);
    const char *argv[] = {"prog", "--verbose="};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_ERROR_UNEXPECTED_ARGUMENT,
                     optix_result_error_code(r));
    assert_non_null(optix_result_error(r));
    assert_string_equal("option '--verbose' does not take an argument",
                        optix_result_error(r));
    assert_false(optix_was_given(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_long_flag_bare_form(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(opt, OPTIX_STORE_TRUE);
    const char *argv[] = {"prog", "--verbose"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_get_bool(r, "verbose"));
    assert_true(optix_was_given(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_short_flag_rejects_equals_value(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(opt, OPTIX_STORE_TRUE);
    const char *argv[] = {"prog", "-v=1"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_ERROR_UNEXPECTED_ARGUMENT,
                     optix_result_error_code(r));
    assert_non_null(optix_result_error(r));
    assert_string_equal("option '-v' does not take an argument",
                        optix_result_error(r));
    assert_false(optix_was_given(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_short_option),
        cmocka_unit_test(test_long_option),
        cmocka_unit_test(test_short_option_with_value),
        cmocka_unit_test(test_long_option_with_value),
        cmocka_unit_test(test_long_option_equals_syntax),
        cmocka_unit_test(test_combined_short_flags),
        cmocka_unit_test(test_int_option),
        cmocka_unit_test(test_int_option_long),
        cmocka_unit_test(test_negative_int_option),
        cmocka_unit_test(test_multiple_options),
        cmocka_unit_test(test_option_with_default),
        cmocka_unit_test(test_option_override_default),
        cmocka_unit_test(test_short_only_option),
        cmocka_unit_test(test_long_only_option),
        cmocka_unit_test(test_option_set_callback),
        cmocka_unit_test(test_long_flag_rejects_equals_value),
        cmocka_unit_test(test_long_flag_rejects_empty_equals),
        cmocka_unit_test(test_long_flag_bare_form),
        cmocka_unit_test(test_short_flag_rejects_equals_value),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
