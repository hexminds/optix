// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

static void test_add_group(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_group *g =
        optix_add_group(p, "Output Options", "Control output format");
    assert_non_null(g);
    optix_free(p);
}

static void test_group_with_options(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_group *g = optix_add_group(p, "Output", "Output options");
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_group_add_option(g, opt);
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_multiple_groups(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_group *g1 = optix_add_group(p, "Input", "Input options");
    struct optix_group *g2 = optix_add_group(p, "Output", "Output options");
    assert_non_null(g1);
    assert_non_null(g2);

    struct optix_option *o1 =
        optix_add_option(p, 'i', "input", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Input file", "input");
    struct optix_option *o2 =
        optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Output file", "output");
    optix_group_add_option(g1, o1);
    optix_group_add_option(g2, o2);

    const char *argv[] = {"prog", "-i", "in.txt", "-o", "out.txt"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("in.txt", optix_get_string(r, "input"));
    assert_string_equal("out.txt", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_mutex_group(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_mutex *m = optix_add_mutex(p, NULL);
    assert_non_null(m);

    struct optix_option *o1 =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    struct optix_option *o2 = optix_add_option(
        p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Quiet", "quiet");
    optix_mutex_add_option(m, o1);
    optix_mutex_add_option(m, o2);

    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_mutex_conflict(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_mutex *m = optix_add_mutex(p, NULL);

    struct optix_option *o1 =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    struct optix_option *o2 = optix_add_option(
        p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Quiet", "quiet");
    optix_mutex_add_option(m, o1);
    optix_mutex_add_option(m, o2);

    const char *argv[] = {"prog", "-v", "-q"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_mutex_with_group(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_group *g =
        optix_add_group(p, "Verbosity", "Verbosity control");
    struct optix_mutex *m = optix_add_mutex(p, g);

    struct optix_option *o1 =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    struct optix_option *o2 = optix_add_option(
        p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Quiet", "quiet");
    optix_mutex_add_option(m, o1);
    optix_mutex_add_option(m, o2);

    const char *argv[] = {"prog", "-q"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_mutex_neither_present(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_mutex *m = optix_add_mutex(p, NULL);

    struct optix_option *o1 =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    struct optix_option *o2 = optix_add_option(
        p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Quiet", "quiet");
    optix_mutex_add_option(m, o1);
    optix_mutex_add_option(m, o2);

    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_add_group),
        cmocka_unit_test(test_group_with_options),
        cmocka_unit_test(test_multiple_groups),
        cmocka_unit_test(test_mutex_group),
        cmocka_unit_test(test_mutex_conflict),
        cmocka_unit_test(test_mutex_with_group),
        cmocka_unit_test(test_mutex_neither_present),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
