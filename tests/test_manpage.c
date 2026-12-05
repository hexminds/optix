#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static void test_generate_manpage_stdout(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "Test program");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");
    int rc = optix_generate_manpage(parser, stdout);
    assert_int_equal(0, rc);
    optix_free(parser);
}

static void test_generate_manpage_file(void **state) {
    (void)state;
    struct optix *parser = optix_new("myapp", "My application");
    optix_add_option(parser, 'h', "help", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Show help", NULL);
    int rc = optix_generate_manpage_file(parser, "test_manpage.1");
    assert_int_equal(0, rc);
    optix_free(parser);
    remove("test_manpage.1");
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_generate_manpage_stdout),
        cmocka_unit_test(test_generate_manpage_file),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
