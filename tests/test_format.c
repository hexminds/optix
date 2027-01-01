// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#define TEST_DUP _dup
#define TEST_DUP2 _dup2
#define TEST_FILENO _fileno
#define TEST_CLOSE _close
#else
#include <unistd.h>
#define TEST_DUP dup
#define TEST_DUP2 dup2
#define TEST_FILENO fileno
#define TEST_CLOSE close
#endif

typedef void (*print_fn)(const struct optix *);
typedef void (*run_fn)(void *ctx);

static char *capture_stdout(run_fn fn, void *ctx) {
    fflush(stdout);
    int saved = TEST_DUP(TEST_FILENO(stdout));
    FILE *tmp = tmpfile();
    if (saved < 0 || !tmp) {
        if (tmp)
            fclose(tmp);
        return NULL;
    }

    TEST_DUP2(TEST_FILENO(tmp), TEST_FILENO(stdout));
    fn(ctx);
    fflush(stdout);
    TEST_DUP2(saved, TEST_FILENO(stdout));
    TEST_CLOSE(saved);
    rewind(tmp);

    size_t capacity = 4096;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (!buffer) {
        fclose(tmp);
        return NULL;
    }

    int ch;
    while ((ch = fgetc(tmp)) != EOF) {
        if (length + 2 > capacity) {
            capacity *= 2;
            char *grown = (char *)realloc(buffer, capacity);
            if (!grown) {
                free(buffer);
                fclose(tmp);
                return NULL;
            }
            buffer = grown;
        }
        buffer[length++] = (char)ch;
    }
    buffer[length] = '\0';
    fclose(tmp);
    return buffer;
}

struct print_ctx {
    print_fn fn;
    const struct optix *parser;
};

static void print_wrapper(void *ctx) {
    struct print_ctx *pc = (struct print_ctx *)ctx;
    pc->fn(pc->parser);
}

static char *capture_output(print_fn fn, const struct optix *parser) {
    struct print_ctx ctx = {fn, parser};
    return capture_stdout(print_wrapper, &ctx);
}

struct parse_ctx {
    struct optix *parser;
    int argc;
    const char **argv;
    struct optix_result *result;
};

static void parse_wrapper(void *ctx) {
    struct parse_ctx *pc = (struct parse_ctx *)ctx;
    pc->result = optix_parse(pc->parser, pc->argc, pc->argv);
}

static void test_help_does_not_crash(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "A test program");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", "verbose");
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    optix_print_help(p);
    optix_free(p);
}

static void test_usage_does_not_crash(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "A test program");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", "verbose");
    optix_print_usage(p);
    optix_free(p);
}

static void test_help_with_description(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "This is a test program description");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Enable verbose output", "verbose");
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file path", "output");
    optix_print_help(p);
    optix_free(p);
}

static void test_help_with_epilog(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    optix_set_epilog(p, "Examples:\n  myprog -o file.txt\n  myprog --verbose");
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    optix_print_help(p);
    optix_free(p);
}

static void test_help_with_groups(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    struct optix_group *g1 =
        optix_add_group(p, "Input Options", "Options for input");
    struct optix_group *g2 =
        optix_add_group(p, "Output Options", "Options for output");
    struct optix_option *o1 =
        optix_add_option(p, 'i', "input", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Input file", "input");
    struct optix_option *o2 =
        optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Output file", "output");
    optix_group_add_option(g1, o1);
    optix_group_add_option(g2, o2);
    optix_print_help(p);
    optix_free(p);
}

static void test_help_with_positional(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    optix_print_help(p);
    optix_free(p);
}

static void test_help_with_metavar(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    struct optix_option *opt =
        optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Output file", "output");
    optix_option_set_metavar(opt, "FILE");
    optix_print_help(p);
    optix_free(p);
}

static void test_help_with_choices(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    struct optix_option *opt =
        optix_add_option(p, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_ENUM,
                         "Color scheme", "color");
    const char *choices[] = {"red", "green", "blue"};
    optix_option_set_choices(opt, choices, 3);
    optix_print_help(p);
    optix_free(p);
}

static void test_usage_with_custom_usage(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    optix_set_usage(p, "myprog [OPTIONS] FILE");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    optix_print_usage(p);
    optix_free(p);
}

static void test_help_minimal(void **state) {
    (void)state;
    struct optix *p = optix_new("minimal", NULL);
    optix_print_help(p);
    optix_free(p);
}

static void test_version_does_not_crash(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    optix_print_version(p);
    optix_free(p);
}

static void test_version_output(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    char *out = capture_output(optix_print_version, p);
    assert_non_null(out);
    assert_string_equal("0.1.0\n", out);
    free(out);
    optix_free(p);
}

static void test_usage_exact_output(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");

    char *out = capture_output(optix_print_usage, p);
    assert_non_null(out);
    assert_string_equal("usage: myprog input\n", out);
    free(out);
    optix_free(p);
}

static void test_help_minimal_exact_output(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", NULL);
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", "verbose");

    char *out = capture_output(optix_print_help, p);
    assert_non_null(out);
    assert_string_equal("usage: myprog [options]\n"
                        "\n"
                        "options:\n"
                        "  -v, --verbose          Verbose output\n",
                        out);
    free(out);
    optix_free(p);
}

static void test_help_sections_and_order(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Demo program.");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");
    struct optix_option *output =
        optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Output file", "output");
    optix_option_set_metavar(output, "FILE");
    optix_set_epilog(p, "Examples: myprog -o file.txt");

    char *out = capture_output(optix_print_help, p);
    assert_non_null(out);
    assert_non_null(strstr(out, "usage: myprog [options] input\n"));
    assert_non_null(strstr(out, "Demo program.\n"));
    assert_non_null(strstr(out, "positional arguments:\n"));
    assert_non_null(strstr(out, "Input file"));
    assert_non_null(strstr(out, "options:\n"));
    assert_non_null(strstr(out, "-o, --output FILE"));
    assert_non_null(strstr(out, "Output file"));
    assert_non_null(strstr(out, "Examples: myprog -o file.txt"));

    const char *description = strstr(out, "Demo program.");
    const char *positionals = strstr(out, "positional arguments:");
    const char *options = strstr(out, "options:");
    const char *epilog = strstr(out, "Examples: myprog -o file.txt");
    assert_true(description < positionals);
    assert_true(positionals < options);
    assert_true(options < epilog);
    free(out);
    optix_free(p);
}

static void test_help_lists_commands(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    optix_add_command(p, "run", "Run the thing", NULL);

    char *out = capture_output(optix_print_help, p);
    assert_non_null(out);
    assert_non_null(strstr(out, "usage: myprog COMMAND\n"));
    assert_non_null(strstr(out, "commands:\n"));
    assert_non_null(strstr(out, "run"));
    assert_non_null(strstr(out, "Run the thing"));
    free(out);
    optix_free(p);
}

static void test_null_parser_prints_nothing(void **state) {
    (void)state;
    char *help = capture_output(optix_print_help, NULL);
    char *usage = capture_output(optix_print_usage, NULL);
    assert_non_null(help);
    assert_non_null(usage);
    assert_string_equal("", help);
    assert_string_equal("", usage);
    free(help);
    free(usage);
}

static void test_help_action_prints_nothing_and_continues(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    struct optix_option *opt = optix_add_option(
        p, 'H', "Help", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Show help", NULL);
    optix_option_set_action(opt, OPTIX_HELP);
    const char *argv[] = {"myprog", "-H"};

    struct parse_ctx ctx = {p, 2, argv, NULL};
    char *out = capture_stdout(parse_wrapper, &ctx);

    assert_non_null(out);
    assert_string_equal("", out);
    assert_non_null(ctx.result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(ctx.result));

    free(out);
    optix_result_free(ctx.result);
    optix_free(p);
}

static void test_version_action_prints_and_continues(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    struct optix_option *opt = optix_add_option(
        p, 0, "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Show version", NULL);
    optix_option_set_action(opt, OPTIX_VERSION);
    const char *argv[] = {"myprog", "--version"};

    struct parse_ctx ctx = {p, 2, argv, NULL};
    char *out = capture_stdout(parse_wrapper, &ctx);

    assert_non_null(out);
    assert_non_null(ctx.result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(ctx.result));

    char expected[64];
    snprintf(expected, sizeof(expected), "%s\n", optix_version_string());
    assert_string_equal(expected, out);

    free(out);
    optix_result_free(ctx.result);
    optix_free(p);
}

static void test_custom_usage_is_ignored(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "Test program");
    optix_set_usage(p, "CUSTOM-USAGE-TOKEN [ARGS]");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");

    char *out = capture_output(optix_print_usage, p);
    assert_non_null(out);
    assert_non_null(strstr(out, "usage: myprog"));
    assert_null(strstr(out, "CUSTOM-USAGE-TOKEN"));
    free(out);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_help_does_not_crash),
        cmocka_unit_test(test_usage_does_not_crash),
        cmocka_unit_test(test_help_with_description),
        cmocka_unit_test(test_help_with_epilog),
        cmocka_unit_test(test_help_with_groups),
        cmocka_unit_test(test_help_with_positional),
        cmocka_unit_test(test_help_with_metavar),
        cmocka_unit_test(test_help_with_choices),
        cmocka_unit_test(test_usage_with_custom_usage),
        cmocka_unit_test(test_help_minimal),
        cmocka_unit_test(test_version_does_not_crash),
        cmocka_unit_test(test_version_output),
        cmocka_unit_test(test_usage_exact_output),
        cmocka_unit_test(test_help_minimal_exact_output),
        cmocka_unit_test(test_help_sections_and_order),
        cmocka_unit_test(test_help_lists_commands),
        cmocka_unit_test(test_null_parser_prints_nothing),
        cmocka_unit_test(test_help_action_prints_nothing_and_continues),
        cmocka_unit_test(test_version_action_prints_and_continues),
        cmocka_unit_test(test_custom_usage_is_ignored),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
