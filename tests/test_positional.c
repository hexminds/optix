// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

static void test_single_positional_string(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");
    const char *argv[] = {"prog", "file.txt"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("file.txt", optix_get_string(r, "input"));
    optix_result_free(r);
    optix_free(p);
}

static void test_single_positional_int(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port number",
                         "port");
    const char *argv[] = {"prog", "8080"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(8080, optix_get_int(r, "port"));
    optix_result_free(r);
    optix_free(p);
}

static void test_two_positionals(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Source",
                         "source");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Destination",
                         "dest");
    const char *argv[] = {"prog", "src.txt", "dst.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("src.txt", optix_get_string(r, "source"));
    assert_string_equal("dst.txt", optix_get_string(r, "dest"));
    optix_result_free(r);
    optix_free(p);
}

static void test_positional_with_options(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input", "input");
    const char *argv[] = {"prog", "-v", "file.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("file.txt", optix_get_string(r, "input"));
    optix_result_free(r);
    optix_free(p);
}

static void test_positional_after_options(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input", "input");
    const char *argv[] = {"prog", "-o", "out.txt", "in.txt"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("out.txt", optix_get_string(r, "output"));
    assert_string_equal("in.txt", optix_get_string(r, "input"));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_star_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    const char *argv[] = {"prog", "a.txt", "b.txt", "c.txt"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)3, optix_get_count(r, "files"));
    assert_string_equal("a.txt", optix_get_string_at(r, "files", 0));
    assert_string_equal("b.txt", optix_get_string_at(r, "files", 1));
    assert_string_equal("c.txt", optix_get_string_at(r, "files", 2));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_star_empty(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)0, optix_get_count(r, "files"));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_plus_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_PLUS, OPTIX_TYPE_STRING, "Files",
                         "files");
    const char *argv[] = {"prog", "a.txt", "b.txt"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)2, optix_get_count(r, "files"));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_question_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING, "File",
                         "file");
    const char *argv[] = {"prog", "file.txt"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("file.txt", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_question_no_value(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING, "File",
                         "file");
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_positional_int_at(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_PLUS, OPTIX_TYPE_INT, "Numbers",
                         "nums");
    const char *argv[] = {"prog", "10", "20", "30"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)3, optix_get_count(r, "nums"));
    assert_int_equal(10, optix_get_int_at(r, "nums", 0));
    assert_int_equal(20, optix_get_int_at(r, "nums", 1));
    assert_int_equal(30, optix_get_int_at(r, "nums", 2));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_two_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'a', "alpha", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Alpha",
                     "alpha");
    optix_add_option(p, 'b', "beta", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Beta",
                     "beta");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Source",
                         "source");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Destination",
                         "dest");
    const char *argv[] = {"prog", "-a", "x", "-b", "y", "src.txt", "dst.txt"};
    struct optix_result *r = optix_parse(p, 7, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("src.txt", optix_get_string(r, "source"));
    assert_string_equal("dst.txt", optix_get_string(r, "dest"));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_three_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    const char *argv[] = {"prog", "a.txt", "b.txt", "c.txt"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal((size_t)3, optix_get_count(r, "files"));
    assert_string_equal("a.txt", optix_get_string_at(r, "files", 0));
    assert_string_equal("b.txt", optix_get_string_at(r, "files", 1));
    assert_string_equal("c.txt", optix_get_string_at(r, "files", 2));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_two_int_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_INT, "Start", "start");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_INT, "End", "end");
    const char *argv[] = {"prog", "10", "20"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(10, optix_get_int(r, "start"));
    assert_int_equal(20, optix_get_int(r, "end"));
    optix_result_free(r);
    optix_free(p);
}

static void test_nargs_plus_empty_error(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_PLUS, OPTIX_TYPE_STRING, "Files",
                         "files");
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_single_positional_string),
        cmocka_unit_test(test_single_positional_int),
        cmocka_unit_test(test_two_positionals),
        cmocka_unit_test(test_positional_with_options),
        cmocka_unit_test(test_positional_after_options),
        cmocka_unit_test(test_nargs_star_positional),
        cmocka_unit_test(test_nargs_star_empty),
        cmocka_unit_test(test_nargs_plus_positional),
        cmocka_unit_test(test_nargs_question_positional),
        cmocka_unit_test(test_nargs_question_no_value),
        cmocka_unit_test(test_positional_int_at),
        cmocka_unit_test(test_nargs_two_positional),
        cmocka_unit_test(test_nargs_three_positional),
        cmocka_unit_test(test_nargs_two_int_positional),
        cmocka_unit_test(test_nargs_plus_empty_error),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
