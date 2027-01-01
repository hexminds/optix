// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>
#include <stdlib.h>
#include <string.h>

static void test_string_type(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                     "name");
    const char *argv[] = {"prog", "-n", "hello"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("hello", optix_get_string(r, "name"));
    optix_result_free(r);
    optix_free(p);
}

static void test_int_type(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port",
                     "port");
    const char *argv[] = {"prog", "-p", "1234"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(1234, optix_get_int(r, "port"));
    optix_result_free(r);
    optix_free(p);
}

static void test_int_negative(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "offset", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Offset",
                     "offset");
    const char *argv[] = {"prog", "-o", "-42"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(-42, optix_get_int(r, "offset"));
    optix_result_free(r);
    optix_free(p);
}

static void test_int_invalid(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port",
                     "port");
    const char *argv[] = {"prog", "-p", "abc"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_uint_type(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 's', "size", OPTIX_NARGS_1, OPTIX_TYPE_UINT, "Size",
                     "size");
    const char *argv[] = {"prog", "-s", "100"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(100u, optix_get_uint(r, "size"));
    optix_result_free(r);
    optix_free(p);
}

static void test_uint_negative_rejected(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 's', "size", OPTIX_NARGS_1, OPTIX_TYPE_UINT, "Size",
                     "size");
    const char *argv[] = {"prog", "-s", "-1"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_float_type(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'r', "rate", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Rate",
                     "rate");
    const char *argv[] = {"prog", "-r", "3.14"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_float_equal(3.14f, optix_get_float(r, "rate"), 1e-5f);
    optix_result_free(r);
    optix_free(p);
}

static void test_float_invalid(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'r', "rate", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Rate",
                     "rate");
    const char *argv[] = {"prog", "-r", "notanumber"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_double_type(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'p', "precision", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE,
                     "Precision", "precision");
    const char *argv[] = {"prog", "-p", "2.718281828"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_double_equal(2.718281828, optix_get_double(r, "precision"), 1e-9);
    optix_result_free(r);
    optix_free(p);
}

static void test_bool_type_true(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'f', "flag", OPTIX_NARGS_1, OPTIX_TYPE_BOOL, "Flag",
                     "flag");
    const char *argv[] = {"prog", "-f", "true"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_get_bool(r, "flag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_bool_type_false(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'f', "flag", OPTIX_NARGS_1, OPTIX_TYPE_BOOL, "Flag",
                     "flag");
    const char *argv[] = {"prog", "-f", "false"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_false(optix_get_bool(r, "flag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_bool_type_yes_no(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'f', "flag", OPTIX_NARGS_1, OPTIX_TYPE_BOOL, "Flag",
                     "flag");
    const char *argv[] = {"prog", "-f", "yes"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_get_bool(r, "flag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_bool_type_1_0(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'f', "flag", OPTIX_NARGS_1, OPTIX_TYPE_BOOL, "Flag",
                     "flag");
    const char *argv[] = {"prog", "-f", "1"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_get_bool(r, "flag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_enum_type(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_ENUM, "Color", "color");
    const char *choices[] = {"red", "green", "blue"};
    optix_option_set_choices(opt, choices, 3);
    const char *argv[] = {"prog", "-c", "red"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("red", optix_get_enum(r, "color"));
    optix_result_free(r);
    optix_free(p);
}

static void test_enum_invalid_choice(void **state) {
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

static void test_string_with_special_chars(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'm', "msg", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Message",
                     "msg");
    const char *argv[] = {"prog", "-m", "hello world with spaces"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("hello world with spaces", optix_get_string(r, "msg"));
    optix_result_free(r);
    optix_free(p);
}

static void test_int_zero(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'n', "num", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Number",
                     "num");
    const char *argv[] = {"prog", "-n", "0"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, optix_get_int(r, "num"));
    optix_result_free(r);
    optix_free(p);
}

static void test_double_scientific_notation(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "val", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE, "Value",
                     "val");
    const char *argv[] = {"prog", "-v", "1.5e2"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_double_equal(150.0, optix_get_double(r, "val"), 1e-9);
    optix_result_free(r);
    optix_free(p);
}

static void test_int_overflow_rejected(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'n', "num", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Number",
                     "num");
    const char *argv[] = {"prog", "-n", "2147483648"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_uint_overflow_rejected(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 's', "size", OPTIX_NARGS_1, OPTIX_TYPE_UINT, "Size",
                     "size");
    const char *argv[] = {"prog", "-s", "4294967296"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_bool_invalid_rejected(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'f', "flag", OPTIX_NARGS_1, OPTIX_TYPE_BOOL, "Flag",
                     "flag");
    const char *argv[] = {"prog", "-f", "maybe"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_string_type),
        cmocka_unit_test(test_int_type),
        cmocka_unit_test(test_int_negative),
        cmocka_unit_test(test_int_invalid),
        cmocka_unit_test(test_uint_type),
        cmocka_unit_test(test_uint_negative_rejected),
        cmocka_unit_test(test_float_type),
        cmocka_unit_test(test_float_invalid),
        cmocka_unit_test(test_double_type),
        cmocka_unit_test(test_bool_type_true),
        cmocka_unit_test(test_bool_type_false),
        cmocka_unit_test(test_bool_type_yes_no),
        cmocka_unit_test(test_bool_type_1_0),
        cmocka_unit_test(test_enum_type),
        cmocka_unit_test(test_enum_invalid_choice),
        cmocka_unit_test(test_string_with_special_chars),
        cmocka_unit_test(test_int_zero),
        cmocka_unit_test(test_double_scientific_notation),
        cmocka_unit_test(test_int_overflow_rejected),
        cmocka_unit_test(test_uint_overflow_rejected),
        cmocka_unit_test(test_bool_invalid_rejected),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
