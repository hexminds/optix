#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_freeze_unfreeze(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    assert_false(optix_is_frozen(parser));
    optix_freeze(parser);
    assert_true(optix_is_frozen(parser));
    optix_free(parser);
}

static void test_threadsafe_parse(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *verbose_opt =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", NULL);
    optix_option_set_action(verbose_opt, OPTIX_STORE_TRUE);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");
    optix_freeze(parser);

    const char *argv[] = {"test", "-v", "-n", "42"};
    struct optix_result *result = optix_parse_threadsafe(parser, 4, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_true(optix_get_bool(result, "verbose"));
    assert_int_equal(42, optix_get_int(result, "count"));
    optix_result_free(result);
    optix_free(parser);
}

static void set_env_value(const char *name, const char *value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void unset_env_value(const char *name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

static void test_freeze_rejects_mutation(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_default(opt, "before");
    optix_freeze(parser);

    assert_null(optix_add_option(parser, 'x', "extra", OPTIX_NARGS_0,
                                 OPTIX_TYPE_NONE, "Extra", NULL));
    assert_null(optix_add_positional(parser, OPTIX_NARGS_QUESTION,
                                     OPTIX_TYPE_STRING, "Pos", "pos"));
    assert_null(optix_add_command(parser, "run", "Run", NULL));
    assert_null(optix_add_group(parser, "Group", NULL));
    assert_null(optix_add_mutex(parser, NULL));

    optix_option_set_default(opt, "after");
    optix_set_prog(parser, "changed");

    FILE *f = fopen("freeze_test.ini", "w");
    assert_non_null(f);
    fprintf(f, "output=after\n");
    fclose(f);
    assert_int_equal(OPTIX_ERROR_INVALID_CONFIG,
                     optix_load_config(parser, "freeze_test.ini"));
    remove("freeze_test.ini");

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_string_equal("before", optix_get_string(result, "output"));
    optix_result_free(result);
    optix_free(parser);
}

static void test_env_does_not_mutate_parser(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_set_env_prefix(parser, "OPTIX_TEST");
    struct optix_option *opt =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_default(opt, "file.txt");
    optix_freeze(parser);

    set_env_value("OPTIX_TEST_OUTPUT", "from_env");
    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse_threadsafe(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_string_equal("from_env", optix_get_string(result, "output"));
    optix_result_free(result);

    unset_env_value("OPTIX_TEST_OUTPUT");
    result = optix_parse_threadsafe(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_string_equal("file.txt", optix_get_string(result, "output"));
    optix_result_free(result);
    optix_free(parser);
}

static void test_threadsafe_no_args(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *verbose_opt =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", NULL);
    optix_option_set_action(verbose_opt, OPTIX_STORE_TRUE);
    optix_freeze(parser);

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse_threadsafe(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_false(optix_get_bool(result, "verbose"));
    optix_result_free(result);
    optix_free(parser);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_freeze_unfreeze),
        cmocka_unit_test(test_threadsafe_parse),
        cmocka_unit_test(test_freeze_rejects_mutation),
        cmocka_unit_test(test_env_does_not_mutate_parser),
        cmocka_unit_test(test_threadsafe_no_args),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
