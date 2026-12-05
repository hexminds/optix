#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static void test_env_prefix(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_set_env_prefix(parser, "MYAPP");
    struct optix_option *opt =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_env(opt, "MYAPP_OUTPUT");
    optix_option_set_default(opt, "default.txt");
    optix_free(parser);
}

static void test_config_file_loading(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_set_fromfile_prefix_chars(parser, "@");
    struct optix_option *name_opt = optix_add_option(
        parser, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name", "name");
    optix_option_set_default(name_opt, "default");
    optix_free(parser);
}

static void test_response_file(void **state) {
    (void)state;
    FILE *f = fopen("test_response.txt", "w");
    assert_non_null(f);
    fprintf(f, "--name test\n--count 10\n");
    fclose(f);

    struct optix *parser = optix_new("test", "test");
    optix_set_fromfile_prefix_chars(parser, "@");
    optix_add_option(parser, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Name", "name");
    optix_add_option(parser, 0, "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count",
                     "count");

    const char *argv[] = {"test", "@test_response.txt"};
    struct optix_result *result = optix_parse(parser, 2, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    const char *name = optix_get_string(result, "name");
    assert_non_null(name);
    assert_string_equal("test", name);
    assert_int_equal(10, optix_get_int(result, "count"));
    optix_result_free(result);
    optix_free(parser);
    remove("test_response.txt");
}

static void test_response_file_long_token(void **state) {
    (void)state;
    FILE *f = fopen("test_response_long.txt", "w");
    assert_non_null(f);
    fprintf(f, "--name ");
    for (int i = 0; i < 5000; i++)
        fputc('a', f);
    fputc('\n', f);
    fclose(f);

    struct optix *parser = optix_new("test", "test");
    optix_set_fromfile_prefix_chars(parser, "@");
    optix_add_option(parser, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Name", "name");

    const char *argv[] = {"test", "@test_response_long.txt"};
    struct optix_result *result = optix_parse(parser, 2, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    const char *name = optix_get_string(result, "name");
    assert_non_null(name);
    assert_int_equal(5000, strlen(name));
    optix_result_free(result);
    optix_free(parser);
    remove("test_response_long.txt");
}

static void test_load_config(void **state) {
    (void)state;
    FILE *f = fopen("test_config.ini", "w");
    assert_non_null(f);
    fprintf(f, "\n# comment\nname=hello\ncount=42\n");
    fclose(f);

    struct optix *parser = optix_new("test", "test");
    optix_add_option(parser, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Name", "name");
    optix_add_option(parser, 0, "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count",
                     "count");

    optix_error_code rc = optix_load_config(parser, "test_config.ini");
    assert_int_equal(OPTIX_OK, rc);

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_string_equal("hello", optix_get_string(result, "name"));
    assert_int_equal(42, optix_get_int(result, "count"));
    optix_result_free(result);
    optix_free(parser);
    remove("test_config.ini");
}

static void test_load_config_long_line(void **state) {
    (void)state;
    FILE *f = fopen("test_config_long.ini", "w");
    assert_non_null(f);
    fprintf(f, "name=");
    for (int i = 0; i < 5000; i++)
        fputc('a', f);
    fputc('\n', f);
    fclose(f);

    struct optix *parser = optix_new("test", "test");
    optix_add_option(parser, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Name", "name");

    assert_int_equal(OPTIX_OK,
                     optix_load_config(parser, "test_config_long.ini"));

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    const char *name = optix_get_string(result, "name");
    assert_non_null(name);
    assert_int_equal(5000, strlen(name));
    optix_result_free(result);
    optix_free(parser);
    remove("test_config_long.ini");
}

static void test_invalid_default_value(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt = optix_add_option(
        parser, 0, "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count", "count");
    optix_option_set_default(opt, "not-a-number");

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_ERROR_INVALID_VALUE,
                     optix_result_error_code(result));
    optix_result_free(result);
    optix_free(parser);
}

static void test_load_config_null(void **state) {
    (void)state;
    assert_int_equal(OPTIX_ERROR_INVALID_CONFIG,
                     optix_load_config(NULL, "file"));
}

static void test_load_config_missing_file(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    assert_int_equal(OPTIX_ERROR_INVALID_CONFIG,
                     optix_load_config(parser, "nonexistent.cfg"));
    optix_free(parser);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_env_prefix),
        cmocka_unit_test(test_config_file_loading),
        cmocka_unit_test(test_response_file),
        cmocka_unit_test(test_response_file_long_token),
        cmocka_unit_test(test_load_config),
        cmocka_unit_test(test_load_config_long_line),
        cmocka_unit_test(test_invalid_default_value),
        cmocka_unit_test(test_load_config_null),
        cmocka_unit_test(test_load_config_missing_file),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
