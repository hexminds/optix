#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *lazy_from_user(void *user_data) {
    (void)user_data;
    return "lazy_value";
}

static const char *lazy_from_env(void *user_data) {
    const char *env = (const char *)user_data;
    const char *val = getenv(env);
    return val ? val : "fallback";
}

static void test_lazy_default_applied(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_lazy_default(opt, lazy_from_user, NULL);

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);
    assert_non_null(result);
    const char *val = optix_get_string(result, "output");
    assert_non_null(val);
    assert_string_equal("lazy_value", val);
    optix_result_free(result);
    optix_free(parser);
}

static void test_lazy_not_called_when_set(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_lazy_default(opt, lazy_from_user, NULL);

    const char *argv[] = {"test", "-o", "explicit"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    assert_non_null(result);
    const char *val = optix_get_string(result, "output");
    assert_non_null(val);
    assert_string_equal("explicit", val);
    optix_result_free(result);
    optix_free(parser);
}

static void test_lazy_clear(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    struct optix_option *opt =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output", "output");
    optix_option_set_lazy_default(opt, lazy_from_user, NULL);
    optix_option_set_lazy_default(opt, NULL, NULL);

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);
    assert_non_null(result);
    const char *val = optix_get_string(result, "output");
    assert_null(val);
    optix_result_free(result);
    optix_free(parser);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_lazy_default_applied),
        cmocka_unit_test(test_lazy_not_called_when_set),
        cmocka_unit_test(test_lazy_clear),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
