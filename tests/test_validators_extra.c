#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static void test_option_set_range_int(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt = optix_add_option(
        parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count", "count");
    optix_option_set_range_int(opt, 1, 100);

    const char *argv[] = {"test", "-n", "50"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_int_equal(50, optix_get_int(result, "count"));
    optix_result_free(result);

    const char *argv2[] = {"test", "-n", "200"};
    struct optix_result *result2 = optix_parse(parser, 3, argv2);
    assert_non_null(result2);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(result2));
    optix_result_free(result2);
    optix_free(parser);
}

static void test_option_set_range_float(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt = optix_add_option(
        parser, 'r', "rate", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Rate", "rate");
    optix_option_set_range_float(opt, 0.0f, 1.0f);

    const char *argv[] = {"test", "-r", "0.5"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    optix_result_free(result);
    optix_free(parser);
}

static void test_option_set_pattern(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt = optix_add_option(
        parser, 'f', "file", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File", "file");
    optix_option_set_pattern(opt, "*.txt");

    const char *argv[] = {"test", "-f", "hello.txt"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    optix_result_free(result);
    optix_free(parser);
}

static void test_validate_nonempty(void **state) {
    (void)state;
    char err[256];
    assert_true(optix_validate_nonempty("hello", err, sizeof(err)));
    assert_false(optix_validate_nonempty("", err, sizeof(err)));
}

static int custom_validator_called = 0;

static bool my_custom_validator(const char *value, char *error_buf,
                                size_t error_buf_size) {
    custom_validator_called = 1;
    if (strlen(value) == 0) {
        snprintf(error_buf, error_buf_size, "value must not be empty");
        return false;
    }
    return true;
}

static void test_option_set_validator_direct(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt = optix_add_option(
        parser, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name", "name");
    optix_option_set_validator(opt, my_custom_validator);

    const char *argv[] = {"test", "-n", "hello"};
    custom_validator_called = 0;
    struct optix_result *result = optix_parse(parser, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_int_equal(1, custom_validator_called);
    optix_result_free(result);

    const char *argv2[] = {"test", "-n", ""};
    custom_validator_called = 0;
    struct optix_result *result2 = optix_parse(parser, 3, argv2);
    assert_int_not_equal(OPTIX_OK, optix_result_error_code(result2));
    assert_int_equal(1, custom_validator_called);
    optix_result_free(result2);
    optix_free(parser);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_option_set_range_int),
        cmocka_unit_test(test_option_set_range_float),
        cmocka_unit_test(test_option_set_pattern),
        cmocka_unit_test(test_validate_nonempty),
        cmocka_unit_test(test_option_set_validator_direct),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
