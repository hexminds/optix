// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

static void test_misspelled_option_gives_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    const char *argv[] = {"prog", "--verbse"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_misspelled_option_error_message(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    const char *argv[] = {"prog", "--verbse"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    const char *err = optix_result_error(r);
    assert_non_null(err);
    optix_result_free(r);
    optix_free(p);
}

static void test_unknown_short_option(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    const char *argv[] = {"prog", "-x"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_correct_option_still_works(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    const char *argv[] = {"prog", "--verbose"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_misspelled_option_gives_error),
        cmocka_unit_test(test_misspelled_option_error_message),
        cmocka_unit_test(test_unknown_short_option),
        cmocka_unit_test(test_correct_option_still_works),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
