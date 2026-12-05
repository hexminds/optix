#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static void test_batch_register(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");

    optix_option_def defs[] = {
        {'v', "verbose", NULL, "Verbose output", NULL, NULL, OPTIX_NARGS_0,
         OPTIX_TYPE_NONE, OPTIX_STORE_TRUE, false},
        {'o', "output", NULL, "Output file", "FILE", NULL, OPTIX_NARGS_1,
         OPTIX_TYPE_STRING, OPTIX_STORE, false},
        {'n', "count", NULL, "Count", "NUM", "1", OPTIX_NARGS_1, OPTIX_TYPE_INT,
         OPTIX_STORE, false},
    };

    int rc = optix_add_options_batch(parser, defs, 3);
    assert_int_equal(0, rc);

    const char *argv[] = {"test", "-v", "-o", "file.txt", "-n", "5"};
    struct optix_result *result = optix_parse(parser, 6, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_true(optix_get_bool(result, "verbose"));
    assert_string_equal("file.txt", optix_get_string(result, "output"));
    assert_int_equal(5, optix_get_int(result, "count"));
    optix_result_free(result);
    optix_free(parser);
}

static void test_batch_single(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");

    optix_option_def defs[] = {
        {'h', "help", NULL, "Show help", NULL, NULL, OPTIX_NARGS_0,
         OPTIX_TYPE_NONE, OPTIX_HELP, false},
    };

    int rc = optix_add_options_batch(parser, defs, 1);
    assert_int_equal(0, rc);
    optix_free(parser);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_batch_register),
        cmocka_unit_test(test_batch_single),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
