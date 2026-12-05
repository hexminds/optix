#include <cmocka.h>
#include <optix/optix.h>
#include <string.h>

static void test_version_string(void **state) {
    (void)state;
    const char *ver = optix_version_string();
    assert_non_null(ver);
    assert_string_equal("0.1.0", ver);
}

static void test_version_components(void **state) {
    (void)state;
    int major = 0, minor = 0, patch = 0;
    optix_version(&major, &minor, &patch);
    assert_int_equal(0, major);
    assert_int_equal(1, minor);
    assert_int_equal(0, patch);
}

static void test_new_and_free(void **state) {
    (void)state;
    struct optix *p = optix_new("myprog", "A test program");
    assert_non_null(p);
    optix_free(p);
}

static void test_new_null_prog(void **state) {
    (void)state;
    struct optix *p = optix_new(NULL, NULL);
    assert_non_null(p);
    optix_free(p);
}

static void test_set_prog(void **state) {
    (void)state;
    struct optix *p = optix_new("old", NULL);
    assert_non_null(p);
    optix_set_prog(p, "new");
    optix_free(p);
}

static void test_set_description(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "old desc");
    assert_non_null(p);
    optix_set_description(p, "new desc");
    optix_free(p);
}

static void test_set_epilog(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_set_epilog(p, "some epilog");
    optix_free(p);
}

static void test_set_usage(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_set_usage(p, "usage: prog [OPTIONS]");
    optix_free(p);
}

static void test_set_prefix_chars(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_set_prefix_chars(p, "-/");
    optix_free(p);
}

static void test_set_fromfile_prefix_chars(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    assert_non_null(p);
    optix_set_fromfile_prefix_chars(p, "@");
    optix_free(p);
}

static void test_add_option_returns_non_null(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *opt =
        optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose output", "verbose");
    assert_non_null(opt);
    optix_free(p);
}

static void test_add_positional_returns_non_null(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *pos = optix_add_positional(
        p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file", "input");
    assert_non_null(pos);
    optix_free(p);
}

static void test_parse_no_args(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_parse_free_null(void **state) {
    (void)state;
    optix_result_free(NULL);
}

static void test_free_null(void **state) {
    (void)state;
    optix_free(NULL);
}

static void test_get_string_default_returns_null(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_null(optix_get_string(r, "nonexistent"));
    optix_result_free(r);
    optix_free(p);
}

static void test_get_int_default_returns_zero(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(0, optix_get_int(r, "nonexistent"));
    optix_result_free(r);
    optix_free(p);
}

static void test_get_bool_default_returns_false(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_false(optix_get_bool(r, "nonexistent"));
    optix_result_free(r);
    optix_free(p);
}

static void test_get_uint_default_returns_zero(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(0u, optix_get_uint(r, "nonexistent"));
    optix_result_free(r);
    optix_free(p);
}

static void test_get_float_default_returns_zero(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_float_equal(0.0f, optix_get_float(r, "nonexistent"), 1e-5f);
    optix_result_free(r);
    optix_free(p);
}

static void test_get_double_default_returns_zero(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_double_equal(0.0, optix_get_double(r, "nonexistent"), 1e-9);
    optix_result_free(r);
    optix_free(p);
}

static void test_get_count_default_returns_zero(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal((size_t)0, optix_get_count(r, "nonexistent"));
    optix_result_free(r);
    optix_free(p);
}

static void test_error_string(void **state) {
    (void)state;
    const char *s = optix_error_string(OPTIX_OK);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_MISSING_ARGUMENT);
    assert_non_null(s);
    s = optix_error_string(OPTIX_ERROR_INVALID_VALUE);
    assert_non_null(s);
}

static void test_result_error_on_success(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    const char *argv[] = {"prog"};
    struct optix_result *r = optix_parse(p, 1, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_null(optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_utf8_strlen_ascii(void **state) {
    (void)state;
    assert_int_equal((size_t)5, optix_utf8_strlen("hello"));
    assert_int_equal((size_t)0, optix_utf8_strlen(""));
    assert_int_equal((size_t)1, optix_utf8_strlen("a"));
}

static void test_utf8_strlen_multibyte(void **state) {
    (void)state;
    assert_int_equal((size_t)1, optix_utf8_strlen("\xC3\xA9"));
    assert_int_equal((size_t)1, optix_utf8_strlen("\xE4\xB8\xAD"));
}

static void test_complete_bash(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "Test");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    const char *argv[] = {"prog"};
    optix_complete_bash(p, 1, argv);
    optix_free(p);
}

static void test_complete_zsh(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "Test");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    const char *argv[] = {"prog"};
    optix_complete_zsh(p, 1, argv);
    optix_free(p);
}

static void test_complete_fish(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "Test");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    const char *argv[] = {"prog"};
    optix_complete_fish(p, 1, argv);
    optix_free(p);
}

static void test_complete_powershell(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", "Test");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    const char *argv[] = {"prog"};
    optix_complete_powershell(p, 1, argv);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_version_string),
        cmocka_unit_test(test_version_components),
        cmocka_unit_test(test_new_and_free),
        cmocka_unit_test(test_new_null_prog),
        cmocka_unit_test(test_set_prog),
        cmocka_unit_test(test_set_description),
        cmocka_unit_test(test_set_epilog),
        cmocka_unit_test(test_set_usage),
        cmocka_unit_test(test_set_prefix_chars),
        cmocka_unit_test(test_set_fromfile_prefix_chars),
        cmocka_unit_test(test_add_option_returns_non_null),
        cmocka_unit_test(test_add_positional_returns_non_null),
        cmocka_unit_test(test_parse_no_args),
        cmocka_unit_test(test_parse_free_null),
        cmocka_unit_test(test_free_null),
        cmocka_unit_test(test_get_string_default_returns_null),
        cmocka_unit_test(test_get_int_default_returns_zero),
        cmocka_unit_test(test_get_bool_default_returns_false),
        cmocka_unit_test(test_get_uint_default_returns_zero),
        cmocka_unit_test(test_get_float_default_returns_zero),
        cmocka_unit_test(test_get_double_default_returns_zero),
        cmocka_unit_test(test_get_count_default_returns_zero),
        cmocka_unit_test(test_error_string),
        cmocka_unit_test(test_result_error_on_success),
        cmocka_unit_test(test_utf8_strlen_ascii),
        cmocka_unit_test(test_utf8_strlen_multibyte),
        cmocka_unit_test(test_complete_bash),
        cmocka_unit_test(test_complete_zsh),
        cmocka_unit_test(test_complete_fish),
        cmocka_unit_test(test_complete_powershell),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
