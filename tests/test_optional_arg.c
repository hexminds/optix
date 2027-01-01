// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>
#include <string.h>

/* Options used by every case:
 *   -t / --tag   OPTIX_NARGS_QUESTION, string, dest "tag"
 *   -I / --include OPTIX_NARGS_1, string, dest "include"
 *   -v           OPTIX_NARGS_0, no value, dest "verbose"
 *   positional   OPTIX_NARGS_STAR, string, dest "files"
 */
static struct optix *make_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 't', "tag", OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                     "Tag", "tag");
    optix_add_option(p, 'I', "include", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Include path", "include");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    return p;
}

static void test_question_short_no_value(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-t"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_was_given(r, "tag"));
    assert_null(optix_get_string(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_attached_value(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-tfoo"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_was_given(r, "tag"));
    assert_string_equal("foo", optix_get_string(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_attached_registered_letter(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-tI"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("I", optix_get_string(r, "tag"));
    assert_false(optix_was_given(r, "include"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_equals_value(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-t=foo"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("foo", optix_get_string(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_equals_empty(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-t="};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_was_given(r, "tag"));
    const char *val = optix_get_string(r, "tag");
    assert_non_null(val);
    assert_string_equal("", val);
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_equals_escape(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-t=="};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("=", optix_get_string(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_must_be_first(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-vt"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_OPTION_NOT_STANDALONE,
                     optix_result_error_code(r));
    assert_non_null(strstr(optix_result_error(r), "first option letter"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_mixed_with_value_rejected(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-vta"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_OPTION_NOT_STANDALONE,
                     optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_short_does_not_consume_next(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-t", "-I", "inc"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_was_given(r, "tag"));
    assert_null(optix_get_string(r, "tag"));
    assert_string_equal("inc", optix_get_string(r, "include"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_long_no_value(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "--tag"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_was_given(r, "tag"));
    assert_null(optix_get_string(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_long_equals_empty(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "--tag="};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *val = optix_get_string(r, "tag");
    assert_non_null(val);
    assert_string_equal("", val);
    optix_result_free(r);
    optix_free(p);
}

static void test_question_long_equals_value(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "--tag=foo"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("foo", optix_get_string(r, "tag"));
    optix_result_free(r);
    optix_free(p);
}

static void test_question_long_does_not_consume_positional(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "--tag", "file1"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_null(optix_get_string(r, "tag"));
    assert_int_equal(1, (int)optix_get_count(r, "files"));
    assert_string_equal("file1", optix_get_string_at(r, "files", 0));
    optix_result_free(r);
    optix_free(p);
}

static void test_required_short_equals_stripped(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-I=foo"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("foo", optix_get_string(r, "include"));
    optix_result_free(r);
    optix_free(p);
}

static void test_required_short_separate_token_not_stripped(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "-I", "=foo"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("=foo", optix_get_string(r, "include"));
    optix_result_free(r);
    optix_free(p);
}

static void test_given_false_for_absent_option_with_default(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt = optix_add_option(
        p, 'd', "depth", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Depth", "depth");
    optix_option_set_default(opt, "9");
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("9", optix_get_string(r, "depth"));
    assert_false(optix_was_given(r, "depth"));
    assert_false(optix_was_given(r, "missing"));
    assert_false(optix_was_given(r, NULL));
    optix_result_free(r);
    optix_free(p);
}

static void test_given_true_for_positional_token(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog", "file1", "file2"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_was_given(r, "files"));
    assert_int_equal(2, (int)optix_get_count(r, "files"));
    optix_result_free(r);
    optix_free(p);
}

static void test_given_false_when_nothing_supplied(void **state) {
    (void)state;
    struct optix *p = make_parser();
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_false(optix_was_given(r, "tag"));
    assert_false(optix_was_given(r, "files"));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_question_short_no_value),
        cmocka_unit_test(test_question_short_attached_value),
        cmocka_unit_test(test_question_short_attached_registered_letter),
        cmocka_unit_test(test_question_short_equals_value),
        cmocka_unit_test(test_question_short_equals_empty),
        cmocka_unit_test(test_question_short_equals_escape),
        cmocka_unit_test(test_question_short_must_be_first),
        cmocka_unit_test(test_question_short_mixed_with_value_rejected),
        cmocka_unit_test(test_question_short_does_not_consume_next),
        cmocka_unit_test(test_question_long_no_value),
        cmocka_unit_test(test_question_long_equals_empty),
        cmocka_unit_test(test_question_long_equals_value),
        cmocka_unit_test(test_question_long_does_not_consume_positional),
        cmocka_unit_test(test_required_short_equals_stripped),
        cmocka_unit_test(test_required_short_separate_token_not_stripped),
        cmocka_unit_test(test_given_false_for_absent_option_with_default),
        cmocka_unit_test(test_given_true_for_positional_token),
        cmocka_unit_test(test_given_false_when_nothing_supplied),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
