#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static void test_export_schema_stdout(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test program");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", NULL);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");
    int rc = optix_export_json_schema(parser, stdout);
    assert_int_equal(0, rc);
    optix_free(parser);
}

static void test_export_schema_file(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test program");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    int rc = optix_export_json_schema_file(parser, "test_schema.json");
    assert_int_equal(0, rc);
    optix_free(parser);
    remove("test_schema.json");
}

static void test_export_values(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");

    const char *argv[] = {"test", "-v", "-n", "42"};
    struct optix_result *result = optix_parse(parser, 4, argv);
    assert_non_null(result);
    int rc = optix_export_json_values(result, stdout);
    assert_int_equal(0, rc);
    optix_result_free(result);
    optix_free(parser);
}

static void test_export_values_file(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");

    const char *argv[] = {"test", "-n", "99"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    assert_non_null(result);
    int rc = optix_export_json_values_file(result, "test_values.json");
    assert_int_equal(0, rc);
    optix_result_free(result);
    optix_free(parser);
    remove("test_values.json");
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_export_schema_stdout),
        cmocka_unit_test(test_export_schema_file),
        cmocka_unit_test(test_export_values),
        cmocka_unit_test(test_export_values_file),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
