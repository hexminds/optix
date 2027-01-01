// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

static void test_missing_required_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name", "name");
    optix_option_set_required(opt, true);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_missing_required_satisfied(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name", "name");
    optix_option_set_required(opt, true);
    const char *argv[] = {"prog", "-n", "test"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_invalid_int_value(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port",
                     "port");
    const char *argv[] = {"prog", "-p", "not_a_number"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_invalid_uint_negative(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 's', "size", OPTIX_NARGS_1, OPTIX_TYPE_UINT, "Size",
                     "size");
    const char *argv[] = {"prog", "-s", "-5"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_invalid_float_value(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'r', "rate", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Rate",
                     "rate");
    const char *argv[] = {"prog", "-r", "xyz"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_invalid_enum_choice(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_ENUM, "Color", "color");
    const char *choices[] = {"red", "green", "blue"};
    optix_option_set_choices(opt, choices, 3);
    const char *argv[] = {"prog", "-c", "yellow"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_error_message_not_null_on_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port",
                     "port");
    const char *argv[] = {"prog", "-p", "abc"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    assert_non_null(optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_error_message_null_on_success(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_null(optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_error_code_ok(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_error_code_various(void **state) {
    (void)state;
    assert_int_equal(0, OPTIX_OK);
    assert_int_not_equal(0, OPTIX_ERROR_UNKNOWN);
    assert_int_not_equal(0, OPTIX_ERROR_MISSING_ARGUMENT);
    assert_int_not_equal(0, OPTIX_ERROR_INVALID_VALUE);
    assert_int_not_equal(0, OPTIX_ERROR_CONFLICT);
}

static void test_error_string_all_codes(void **state) {
    (void)state;
    const char *s;
    s = optix_error_string(OPTIX_OK);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_UNKNOWN);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_MISSING_ARGUMENT);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_UNEXPECTED_ARGUMENT);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_INVALID_VALUE);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_TOO_MANY_ARGUMENTS);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_AMBIGUOUS_OPTION);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_CONFLICT);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_OUT_OF_MEMORY);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_INVALID_CONFIG);
    assert_non_null(s);
}

static void test_mutex_conflict_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_mutex *m = optix_add_mutex(p, NULL);
    struct optix_option *o1 = optix_add_option(
        p, 'a', "alpha", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Alpha", "alpha");
    struct optix_option *o2 = optix_add_option(p, 'b', "beta", OPTIX_NARGS_0,
                                               OPTIX_TYPE_NONE, "Beta", "beta");
    optix_mutex_add_option(m, o1);
    optix_mutex_add_option(m, o2);

    const char *argv[] = {"prog", "-a", "-b"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_unknown_option_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    const char *argv[] = {"prog", "--unknown"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_UNKNOWN, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_ambiguous_option_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 0, "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Verbose",
                     "verbose");
    optix_add_option(p, 0, "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Version",
                     "version");
    const char *argv[] = {"prog", "--ver"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_AMBIGUOUS_OPTION, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_unexpected_positional_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    const char *argv[] = {"prog", "unexpected"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_missing_option_value_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                     "name");
    const char *argv[] = {"prog", "-n"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_MISSING_ARGUMENT, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_missing_required_option),
        cmocka_unit_test(test_missing_required_satisfied),
        cmocka_unit_test(test_invalid_int_value),
        cmocka_unit_test(test_invalid_uint_negative),
        cmocka_unit_test(test_invalid_float_value),
        cmocka_unit_test(test_invalid_enum_choice),
        cmocka_unit_test(test_error_message_not_null_on_error),
        cmocka_unit_test(test_error_message_null_on_success),
        cmocka_unit_test(test_error_code_ok),
        cmocka_unit_test(test_error_code_various),
        cmocka_unit_test(test_error_string_all_codes),
        cmocka_unit_test(test_mutex_conflict_error),
        cmocka_unit_test(test_unknown_option_error),
        cmocka_unit_test(test_ambiguous_option_error),
        cmocka_unit_test(test_unexpected_positional_error),
        cmocka_unit_test(test_missing_option_value_error),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
