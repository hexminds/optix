// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

static void test_store_action(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name", "name");
    optix_option_set_action(opt, OPTIX_STORE);
    const char *argv[] = {"prog", "-n", "test"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("test", optix_get_string(r, "name"));
    optix_result_free(r);
    optix_free(p);
}

static void test_store_true(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(opt, OPTIX_STORE_TRUE);
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_store_true_not_present(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(opt, OPTIX_STORE_TRUE);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_false(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_store_false(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Quiet", "quiet");
    optix_option_set_action(opt, OPTIX_STORE_FALSE);
    const char *argv[] = {"prog", "-q"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_false(optix_get_bool(r, "quiet"));
    optix_result_free(r);
    optix_free(p);
}

static void test_store_const(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(opt, OPTIX_STORE_CONST);
    optix_option_set_const(opt, "yes");
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("yes", optix_get_string(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_count_single(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbosity", "verbose");
    optix_option_set_action(opt, OPTIX_COUNT);
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(1, optix_get_int(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_count_multiple(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbosity", "verbose");
    optix_option_set_action(opt, OPTIX_COUNT);
    const char *argv[] = {"prog", "-v", "-v", "-v"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(3, optix_get_int(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_count_combined_flags(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbosity", "verbose");
    optix_option_set_action(opt, OPTIX_COUNT);
    const char *argv[] = {"prog", "-vvv"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(3, optix_get_int(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_count_not_present(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbosity", "verbose");
    optix_option_set_action(opt, OPTIX_COUNT);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, optix_get_int(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_append_single(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'I', "include", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Include paths", "includes");
    optix_option_set_action(opt, OPTIX_APPEND);
    const char *argv[] = {"prog", "-I", "/usr/include"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)1, optix_get_count(r, "includes"));
    assert_string_equal("/usr/include", optix_get_string_at(r, "includes", 0));
    optix_result_free(r);
    optix_free(p);
}

static void test_append_multiple(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'I', "include", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Include paths", "includes");
    optix_option_set_action(opt, OPTIX_APPEND);
    const char *argv[] = {"prog", "-I", "/usr/include", "-I",
                          "/usr/local/include"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)2, optix_get_count(r, "includes"));
    assert_string_equal("/usr/include", optix_get_string_at(r, "includes", 0));
    assert_string_equal("/usr/local/include",
                        optix_get_string_at(r, "includes", 1));
    optix_result_free(r);
    optix_free(p);
}

static void test_help_action(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "Test program");
    optix_add_option(p, 'h', "help", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Show help", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'H', "Help", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Show help", NULL);
    optix_option_set_action(opt, OPTIX_HELP);
    const char *argv[] = {"prog", "-h"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    optix_result_free(r);
    optix_free(p);
}

static void test_version_action(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "Test program");
    struct optix_option *opt = optix_add_option(
        p, 0, "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Show version", NULL);
    optix_option_set_action(opt, OPTIX_VERSION);
    const char *argv[] = {"prog", "--version"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_non_null(r);
    optix_result_free(r);
    optix_free(p);
}

static void test_extend_single(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_action(opt, OPTIX_EXTEND);
    const char *argv[] = {"prog", "-o", "file.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)1, optix_get_count(r, "output"));
    assert_string_equal("file.txt", optix_get_string_at(r, "output", 0));
    optix_result_free(r);
    optix_free(p);
}

static void test_extend_multiple(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_action(opt, OPTIX_EXTEND);
    const char *argv[] = {"prog", "-o", "a", "-o", "b", "-o", "c"};
    struct optix_result *r = optix_parse(p, 7, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)3, optix_get_count(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_store_false_not_present(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Quiet", "quiet");
    optix_option_set_action(opt, OPTIX_STORE_FALSE);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_false(optix_get_bool(r, "quiet"));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_store_action),
        cmocka_unit_test(test_store_true),
        cmocka_unit_test(test_store_true_not_present),
        cmocka_unit_test(test_store_false),
        cmocka_unit_test(test_store_const),
        cmocka_unit_test(test_count_single),
        cmocka_unit_test(test_count_multiple),
        cmocka_unit_test(test_count_combined_flags),
        cmocka_unit_test(test_count_not_present),
        cmocka_unit_test(test_append_single),
        cmocka_unit_test(test_append_multiple),
        cmocka_unit_test(test_help_action),
        cmocka_unit_test(test_version_action),
        cmocka_unit_test(test_extend_single),
        cmocka_unit_test(test_extend_multiple),
        cmocka_unit_test(test_store_false_not_present),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
