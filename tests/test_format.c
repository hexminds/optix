#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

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
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
