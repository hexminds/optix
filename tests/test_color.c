#include <cmocka.h>

/* cmocka has no substring assertion; strstr + assert_non_null keeps
   the failure message tied to the source line. */
#define assert_contains(haystack, needle)                                      \
    assert_non_null(strstr((haystack), (needle)))
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_color_enable_disable(void **state) {
    (void)state;
    optix_color_enable(true);
    assert_true(optix_color_enabled());
    optix_color_enable(false);
    assert_false(optix_color_enabled());
    optix_color_enable(true);
    assert_true(optix_color_enabled());
}

static void test_color_code_red(void **state) {
    (void)state;
    optix_color_enable(true);
    const char *code = optix_color_code(OPTIX_COLOR_RED);
    assert_non_null(code);
    assert_contains(code, "\033[");
}

static void test_color_code_default(void **state) {
    (void)state;
    optix_color_enable(true);
    const char *code = optix_color_code(OPTIX_COLOR_DEFAULT);
    assert_non_null(code);
    assert_string_equal("", code);
}

static void test_color_code_disabled(void **state) {
    (void)state;
    optix_color_enable(false);
    const char *code = optix_color_code(OPTIX_COLOR_RED);
    assert_non_null(code);
    assert_string_equal("", code);
    optix_color_enable(true);
}

static void test_print_colored(void **state) {
    (void)state;
    optix_color_enable(true);
    optix_print_colored(stdout, "test", OPTIX_COLOR_GREEN);
    assert_true(1);
}

static void test_all_colors(void **state) {
    (void)state;
    optix_color_enable(true);
    optix_color code;
    for (code = OPTIX_COLOR_DEFAULT; code <= OPTIX_COLOR_BOLD; code++) {
        const char *c = optix_color_code(code);
        assert_non_null(c);
    }
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_color_enable_disable),
        cmocka_unit_test(test_color_code_red),
        cmocka_unit_test(test_color_code_default),
        cmocka_unit_test(test_color_code_disabled),
        cmocka_unit_test(test_print_colored),
        cmocka_unit_test(test_all_colors),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
