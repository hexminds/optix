// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

/* Parser A: -t (optional argument) plus a greedy positional list. */
static struct optix *make_greedy_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 't', "tag", OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                     "Tag", "tag");
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    return p;
}

/* Parser B: a single required positional, so the second token overflows. */
static struct optix *make_single_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File", "file");
    return p;
}

static void test_dashdash_keeps_option_like_token(void **state) {
    (void)state;
    struct optix *p = make_greedy_parser();
    const char *argv[] = {"prog", "--", "-t"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(1, (int)optix_get_count(r, "files"));
    assert_string_equal("-t", optix_get_string_at(r, "files", 0));
    assert_false(optix_was_given(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_dashdash_keeps_negative_number(void **state) {
    (void)state;
    struct optix *p = make_greedy_parser();
    const char *argv[] = {"prog", "--", "-5"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-5", optix_get_string_at(r, "files", 0));
    optix_result_free(r);
    optix_free(p);
}

static void test_dashdash_keeps_long_like_token(void **state) {
    (void)state;
    struct optix *p = make_greedy_parser();
    const char *argv[] = {"prog", "--", "--tag=x"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("--tag=x", optix_get_string_at(r, "files", 0));
    assert_false(optix_was_given(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_dashdash_collects_in_order(void **state) {
    (void)state;
    struct optix *p = make_greedy_parser();
    const char *argv[] = {"prog", "--", "a", "-b", "c"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(3, (int)optix_get_count(r, "files"));
    assert_string_equal("a", optix_get_string_at(r, "files", 0));
    assert_string_equal("-b", optix_get_string_at(r, "files", 1));
    assert_string_equal("c", optix_get_string_at(r, "files", 2));
    optix_result_free(r);
    optix_free(p);
}

static void test_dashdash_alone(void **state) {
    (void)state;
    struct optix *p = make_greedy_parser();
    const char *argv[] = {"prog", "--"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, (int)optix_get_count(r, "files"));
    optix_result_free(r);
    optix_free(p);
}

static void test_dashdash_after_optional_option(void **state) {
    (void)state;
    struct optix *p = make_greedy_parser();
    const char *argv[] = {"prog", "-t", "--", "-x"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_was_given(r, "tag"));
    assert_null(optix_get_string(r, "tag"));
    assert_string_equal("-x", optix_get_string_at(r, "files", 0));
    optix_result_free(r);
    optix_free(p);
}

static void test_dashdash_in_response_file(void **state) {
    (void)state;
    FILE *fp = fopen("test_double_dash.rsp", "wb");
    assert_non_null(fp);
    fputs("--\n-t\n", fp);
    fclose(fp);
    struct optix *p = make_greedy_parser();
    optix_set_fromfile_prefix_chars(p, "@");
    const char *argv[] = {"prog", "@test_double_dash.rsp"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(1, (int)optix_get_count(r, "files"));
    assert_string_equal("-t", optix_get_string_at(r, "files", 0));
    optix_result_free(r);
    optix_free(p);
    remove("test_double_dash.rsp");
}

static void test_dashdash_overflow_still_diagnosed(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "--", "a", "b"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_ERROR_UNEXPECTED_ARGUMENT,
                     optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_dashdash_fills_single_slot(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "--", "-t"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-t", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_dashdash_keeps_option_like_token),
        cmocka_unit_test(test_dashdash_keeps_negative_number),
        cmocka_unit_test(test_dashdash_keeps_long_like_token),
        cmocka_unit_test(test_dashdash_collects_in_order),
        cmocka_unit_test(test_dashdash_alone),
        cmocka_unit_test(test_dashdash_after_optional_option),
        cmocka_unit_test(test_dashdash_in_response_file),
        cmocka_unit_test(test_dashdash_overflow_still_diagnosed),
        cmocka_unit_test(test_dashdash_fills_single_slot),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
