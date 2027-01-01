// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

/* Test declarations from each test file */

static void test_main_version_string(void **state) {
    (void)state;
    const char *ver = optix_version_string();
    assert_non_null(ver);
    assert_string_equal("0.1.0", ver);
}

static void test_main_version_components(void **state) {
    (void)state;
    int major = 0, minor = 0, patch = 0;
    optix_version(&major, &minor, &patch);
    assert_int_equal(0, major);
    assert_int_equal(1, minor);
    assert_int_equal(0, patch);
}

static void test_main_basic_new_free(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "desc");
    assert_non_null(p);
    optix_free(p);
}

static void test_main_parse_empty(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_main_short_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_main_long_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    const char *argv[] = {"prog", "--output", "file.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("file.txt", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_main_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input", "input");
    const char *argv[] = {"prog", "data.txt"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("data.txt", optix_get_string(r, "input"));
    optix_result_free(r);
    optix_free(p);
}

static void test_main_int_type(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port",
                     "port");
    const char *argv[] = {"prog", "-p", "8080"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(8080, optix_get_int(r, "port"));
    optix_result_free(r);
    optix_free(p);
}

static void test_main_bool_type(void **state) {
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

static void test_main_store_true(void **state) {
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

static void test_main_count(void **state) {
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

static void test_main_group(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_group *g = optix_add_group(p, "Options", "Test options");
    struct optix_option *o =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_group_add_option(g, o);
    optix_free(p);
}

static void test_main_mutex(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_mutex *m = optix_add_mutex(p, NULL);
    struct optix_option *o1 = optix_add_option(
        p, 'a', "alpha", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Alpha", "alpha");
    struct optix_option *o2 = optix_add_option(p, 'b', "beta", OPTIX_NARGS_0,
                                               OPTIX_TYPE_NONE, "Beta", "beta");
    optix_mutex_add_option(m, o1);
    optix_mutex_add_option(m, o2);

    const char *argv[] = {"prog", "-a"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_main_command(void **state) {
    (void)state;
    struct optix *p = optix_new("git", "Version control");
    struct optix_command *cmd =
        optix_add_command(p, "commit", "Record changes", NULL);
    assert_non_null(cmd);
    struct optix *sub = optix_command_get_parser(cmd);
    assert_non_null(sub);
    optix_free(p);
}

static void test_main_error_handling(void **state) {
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

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_main_version_string),
        cmocka_unit_test(test_main_version_components),
        cmocka_unit_test(test_main_basic_new_free),
        cmocka_unit_test(test_main_parse_empty),
        cmocka_unit_test(test_main_short_option),
        cmocka_unit_test(test_main_long_option),
        cmocka_unit_test(test_main_positional),
        cmocka_unit_test(test_main_int_type),
        cmocka_unit_test(test_main_bool_type),
        cmocka_unit_test(test_main_store_true),
        cmocka_unit_test(test_main_count),
        cmocka_unit_test(test_main_group),
        cmocka_unit_test(test_main_mutex),
        cmocka_unit_test(test_main_command),
        cmocka_unit_test(test_main_error_handling),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
