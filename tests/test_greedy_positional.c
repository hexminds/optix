// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

/* One flag, one value-taking option, and one greedy positional last. */
static struct optix *make_star_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *v =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(v, OPTIX_STORE_TRUE);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    return p;
}

/* Greedy positional plus a declared subcommand with its own positional. */
static struct optix *make_command_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *v =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(v, OPTIX_STORE_TRUE);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    struct optix_command *cmd =
        optix_add_command(p, "commit", "Record changes", NULL);
    struct optix *sub = optix_command_get_parser(cmd);
    optix_add_positional(sub, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File",
                         "childfile");
    return p;
}

static struct optix *make_plus_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *v =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(v, OPTIX_STORE_TRUE);
    optix_add_positional(p, OPTIX_NARGS_PLUS, OPTIX_TYPE_STRING, "Files",
                         "files");
    return p;
}

static void assert_files(struct optix_result *r, size_t count,
                         const char **values) {
    assert_int_equal((int)count, (int)optix_get_count(r, "files"));
    for (size_t i = 0; i < count; i++) {
        assert_string_equal(values[i], optix_get_string_at(r, "files", i));
    }
}

static void test_star_flag_between_values(void **state) {
    (void)state;
    struct optix *p = make_star_parser();
    const char *argv[] = {"prog", "a", "-v", "b"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "b"};
    assert_files(r, 2, expected);
    assert_true(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_required_value_option_between_values(void **state) {
    (void)state;
    struct optix *p = make_star_parser();
    const char *argv[] = {"prog", "a", "-o", "out", "b"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "b"};
    assert_files(r, 2, expected);
    assert_string_equal("out", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_double_dash_between_values(void **state) {
    (void)state;
    struct optix *p = make_star_parser();
    const char *argv[] = {"prog", "a", "--", "-x"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "-x"};
    assert_files(r, 2, expected);
    optix_result_free(r);
    optix_free(p);
}

static void test_star_negative_number_after_flag(void **state) {
    (void)state;
    struct optix *p = make_star_parser();
    const char *argv[] = {"prog", "a", "-v", "-1.44"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "-1.44"};
    assert_files(r, 2, expected);
    assert_true(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_values_keep_order_across_options(void **state) {
    (void)state;
    struct optix *p = make_star_parser();
    const char *argv[] = {"prog", "a", "-v", "b", "-o", "out", "c"};
    struct optix_result *r = optix_parse(p, 7, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "b", "c"};
    assert_files(r, 3, expected);
    assert_true(optix_get_bool(r, "verbose"));
    assert_string_equal("out", optix_get_string(r, "output"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_command_after_value_is_positional(void **state) {
    (void)state;
    struct optix *p = make_command_parser();
    const char *argv[] = {"prog", "a", "commit", "child"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "commit", "child"};
    assert_files(r, 3, expected);
    assert_null(optix_get_string(r, "childfile"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_command_after_flag(void **state) {
    (void)state;
    struct optix *p = make_command_parser();
    const char *argv[] = {"prog", "-v", "commit", "child"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, (int)optix_get_count(r, "files"));
    assert_string_equal("child", optix_get_string(r, "childfile"));
    assert_true(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_command_after_value_option(void **state) {
    (void)state;
    struct optix *p = make_command_parser();
    const char *argv[] = {"prog", "-o", "out", "commit", "child"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, (int)optix_get_count(r, "files"));
    assert_string_equal("out", optix_get_string(r, "output"));
    assert_string_equal("child", optix_get_string(r, "childfile"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_double_dash_keeps_command_name(void **state) {
    (void)state;
    struct optix *p = make_command_parser();
    const char *argv[] = {"prog", "a", "--", "commit", "child"};
    struct optix_result *r = optix_parse(p, 5, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "commit", "child"};
    assert_files(r, 3, expected);
    assert_null(optix_get_string(r, "childfile"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_response_file_after_value(void **state) {
    (void)state;
    FILE *fp = fopen("test_greedy_positional.rsp", "wb");
    assert_non_null(fp);
    fputs("b\nc\n", fp);
    fclose(fp);
    struct optix *p = make_star_parser();
    optix_set_fromfile_prefix_chars(p, "@");
    const char *argv[] = {"prog", "a", "@test_greedy_positional.rsp"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "b", "c"};
    assert_files(r, 3, expected);
    optix_result_free(r);
    optix_free(p);
    remove("test_greedy_positional.rsp");
}

static void test_star_outer_value_after_response_file(void **state) {
    (void)state;
    FILE *fp = fopen("test_greedy_positional.rsp", "wb");
    assert_non_null(fp);
    fputs("rspchild\n", fp);
    fclose(fp);
    struct optix *p = make_star_parser();
    optix_set_fromfile_prefix_chars(p, "@");
    const char *argv[] = {"prog", "@test_greedy_positional.rsp", "outer"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"rspchild", "outer"};
    assert_files(r, 2, expected);
    optix_result_free(r);
    optix_free(p);
    remove("test_greedy_positional.rsp");
}

static void test_star_flag_after_values(void **state) {
    (void)state;
    struct optix *p = make_star_parser();
    const char *argv[] = {"prog", "a", "b", "-v"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a", "b"};
    assert_files(r, 2, expected);
    assert_true(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_star_empty_with_flag(void **state) {
    (void)state;
    struct optix *p = make_star_parser();
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, (int)optix_get_count(r, "files"));
    assert_true(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_plus_continues_after_flag(void **state) {
    (void)state;
    struct optix *p = make_plus_parser();
    const char *argv[] = {"prog", "a", "-v"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    const char *expected[] = {"a"};
    assert_files(r, 1, expected);
    assert_true(optix_get_bool(r, "verbose"));
    optix_result_free(r);
    optix_free(p);
}

static void test_plus_empty_with_flag_still_fails(void **state) {
    (void)state;
    struct optix *p = make_plus_parser();
    const char *argv[] = {"prog", "-v"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_star_flag_between_values),
        cmocka_unit_test(test_star_required_value_option_between_values),
        cmocka_unit_test(test_star_double_dash_between_values),
        cmocka_unit_test(test_star_negative_number_after_flag),
        cmocka_unit_test(test_star_values_keep_order_across_options),
        cmocka_unit_test(test_star_command_after_value_is_positional),
        cmocka_unit_test(test_star_command_after_flag),
        cmocka_unit_test(test_star_command_after_value_option),
        cmocka_unit_test(test_star_double_dash_keeps_command_name),
        cmocka_unit_test(test_star_response_file_after_value),
        cmocka_unit_test(test_star_outer_value_after_response_file),
        cmocka_unit_test(test_star_flag_after_values),
        cmocka_unit_test(test_star_empty_with_flag),
        cmocka_unit_test(test_plus_continues_after_flag),
        cmocka_unit_test(test_plus_empty_with_flag_still_fails),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
