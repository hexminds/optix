// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

static int commit_called = 0;
static int push_called = 0;

static void commit_cb(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    commit_called = 1;
}

static void push_cb(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    push_called = 1;
}

static void test_add_command(void **state) {
    (void)state;
    struct optix *p = optix_new("git", "Git version control");
    struct optix_command *cmd =
        optix_add_command(p, "commit", "Record changes", NULL);
    assert_non_null(cmd);
    optix_free(p);
}

static void test_command_get_parser(void **state) {
    (void)state;
    struct optix *p = optix_new("git", "Git version control");
    struct optix_command *cmd =
        optix_add_command(p, "commit", "Record changes", NULL);
    assert_non_null(cmd);
    struct optix *sub = optix_command_get_parser(cmd);
    assert_non_null(sub);
    optix_free(p);
}

static void test_subcommand_basic(void **state) {
    (void)state;
    struct optix *p = optix_new("git", "Git version control");
    struct optix_command *cmd =
        optix_add_command(p, "commit", "Record changes", commit_cb);
    struct optix *sub = optix_command_get_parser(cmd);
    optix_add_option(sub, 'm', "message", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Commit message", "message");

    const char *argv[] = {"git", "commit", "-m", "initial commit"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("initial commit", optix_get_string(r, "message"));
    optix_result_free(r);
    optix_free(p);
}

static void test_subcommand_callback(void **state) {
    (void)state;
    commit_called = 0;
    struct optix *p = optix_new("git", "Git version control");
    struct optix_command *cmd =
        optix_add_command(p, "commit", "Record changes", commit_cb);
    struct optix *sub = optix_command_get_parser(cmd);
    optix_add_option(sub, 'm', "message", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Message", "message");

    const char *argv[] = {"git", "commit", "-m", "test"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(1, commit_called);
    optix_result_free(r);
    optix_free(p);
}

static void test_multiple_subcommands(void **state) {
    (void)state;
    commit_called = 0;
    push_called = 0;
    struct optix *p = optix_new("git", "Git version control");

    struct optix_command *c1 =
        optix_add_command(p, "commit", "Record changes", commit_cb);
    struct optix_command *c2 =
        optix_add_command(p, "push", "Update remote", push_cb);

    struct optix *s1 = optix_command_get_parser(c1);
    optix_add_option(s1, 'm', "message", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Message", "message");

    struct optix *s2 = optix_command_get_parser(c2);
    optix_add_option(s2, 'f', "force", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Force push", "force");

    const char *argv[] = {"git", "push", "-f"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(1, push_called);
    assert_int_equal(0, commit_called);
    optix_result_free(r);
    optix_free(p);
}

static void test_subcommand_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("tool", NULL);
    struct optix_command *cmd =
        optix_add_command(p, "clone", "Clone a repo", NULL);
    struct optix *sub = optix_command_get_parser(cmd);
    optix_add_positional(sub, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Repository URL", "repo");

    const char *argv[] = {"tool", "clone", "https://github.com/user/repo"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("https://github.com/user/repo",
                        optix_get_string(r, "repo"));
    optix_result_free(r);
    optix_free(p);
}

static void test_subcommand_append_values(void **state) {
    (void)state;
    struct optix *p = optix_new("tool", NULL);
    struct optix_command *cmd = optix_add_command(p, "run", NULL, NULL);
    struct optix *sub = optix_command_get_parser(cmd);
    struct optix_option *tag = optix_add_option(
        sub, 't', "tag", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Tag", "tag");
    optix_option_set_action(tag, OPTIX_APPEND);

    const char *argv[] = {"tool", "run", "--tag", "alpha", "--tag", "beta"};
    struct optix_result *r = optix_parse(p, 6, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(2, optix_get_count(r, "tag"));
    assert_string_equal("alpha", optix_get_string_at(r, "tag", 0));
    assert_string_equal("beta", optix_get_string_at(r, "tag", 1));
    optix_result_free(r);
    optix_free(p);
}

static void test_subcommand_callback_skipped_on_failure(void **state) {
    (void)state;
    commit_called = 0;
    struct optix *p = optix_new("git", "Git version control");
    struct optix_command *cmd =
        optix_add_command(p, "commit", "Record changes", commit_cb);
    struct optix *sub = optix_command_get_parser(cmd);
    optix_add_option(sub, 'm', "message", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Message", "message");

    const char *argv[] = {"git", "commit", "--unknown"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_non_null(r);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(0, commit_called);
    optix_result_free(r);
    optix_free(p);
}

static void test_unknown_subcommand(void **state) {
    (void)state;
    struct optix *p = optix_new("git", "Git version control");
    optix_add_command(p, "commit", "Record changes", NULL);

    const char *argv[] = {"git", "unknown"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_no_subcommand(void **state) {
    (void)state;
    struct optix *p = optix_new("git", "Git version control");
    optix_add_command(p, "commit", "Record changes", commit_cb);

    const char *argv[] = {"git"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_non_null(r);
    optix_result_free(r);
    optix_free(p);
}

static void test_fixed_command_after_value_is_positional(void **state) {
    (void)state;
    commit_called = 0;
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File", "file");
    optix_add_command(p, "commit", "Record changes", commit_cb);

    const char *argv[] = {"prog", "a", "commit"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_ERROR_UNEXPECTED_ARGUMENT,
                     optix_result_error_code(r));
    assert_int_equal(0, commit_called);
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_add_command),
        cmocka_unit_test(test_command_get_parser),
        cmocka_unit_test(test_subcommand_basic),
        cmocka_unit_test(test_subcommand_callback),
        cmocka_unit_test(test_multiple_subcommands),
        cmocka_unit_test(test_subcommand_positional),
        cmocka_unit_test(test_subcommand_append_values),
        cmocka_unit_test(test_subcommand_callback_skipped_on_failure),
        cmocka_unit_test(test_unknown_subcommand),
        cmocka_unit_test(test_fixed_command_after_value_is_positional),
        cmocka_unit_test(test_no_subcommand),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
