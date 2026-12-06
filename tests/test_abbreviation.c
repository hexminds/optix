/* Coverage for ADR-0002: abbreviated long options warn, do not apply a
 * value, and do not produce an executable result; parsing still continues. */

#include <cmocka.h>
#include <optix/optix.h>

#include <string.h>

#define assert_contains(haystack, needle)                                      \
    assert_non_null(strstr((haystack), (needle)))

static struct optix *new_abbreviation_parser(void) {
    struct optix *parser = optix_new("prog", NULL);
    optix_add_option(parser, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Name", "name");
    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port",
                     "port");
    return parser;
}

static void test_unique_abbreviation_warns_and_blocks(void **state) {
    (void)state;
    struct optix *p = new_abbreviation_parser();
    const char *argv[] = {"prog", "--nam", "foo"};
    struct optix_result *r = optix_parse(p, 3, argv);

    assert_int_equal(OPTIX_ERROR_ABBREVIATED_OPTION,
                     optix_result_error_code(r));
    const char *msg = optix_result_error(r);
    assert_non_null(msg);
    assert_contains(msg, "--nam");
    assert_contains(msg, "--name");

    optix_result_free(r);
    optix_free(p);
}

static void test_ambiguous_abbreviation_lists_candidates(void **state) {
    (void)state;
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 0, "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Verbose",
                     "verbose");
    optix_add_option(p, 0, "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Version",
                     "version");
    optix_add_option(p, 0, "verbosity", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbosity", "verbosity");

    const char *argv[] = {"prog", "--ver"};
    struct optix_result *r = optix_parse(p, 2, argv);

    assert_int_equal(OPTIX_ERROR_AMBIGUOUS_OPTION, optix_result_error_code(r));
    const char *msg = optix_result_error(r);
    assert_non_null(msg);
    assert_contains(msg, "--verbose");
    assert_contains(msg, "--version");
    assert_contains(msg, "--verbosity");

    optix_result_free(r);
    optix_free(p);
}

static void test_exact_name_is_unaffected(void **state) {
    (void)state;
    struct optix *p = new_abbreviation_parser();
    const char *argv[] = {"prog", "--name", "foo"};
    struct optix_result *r = optix_parse(p, 3, argv);

    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("foo", optix_get_string(r, "name"));

    optix_result_free(r);
    optix_free(p);
}

static void test_parsing_continues_after_abbreviation(void **state) {
    (void)state;
    struct optix *p = new_abbreviation_parser();
    /* The bad token must not stop the loop: --port is parsed afterwards. */
    const char *argv[] = {"prog", "--nam", "foo", "--port", "8080"};
    struct optix_result *r = optix_parse(p, 5, argv);

    assert_int_equal(OPTIX_ERROR_ABBREVIATED_OPTION,
                     optix_result_error_code(r));
    assert_int_equal(8080, optix_get_int(r, "port"));

    optix_result_free(r);
    optix_free(p);
}

static void test_no_value_applied_for_abbreviation(void **state) {
    (void)state;
    struct optix *p = new_abbreviation_parser();
    const char *argv[] = {"prog", "--nam=foo"};
    struct optix_result *r = optix_parse(p, 2, argv);

    assert_int_equal(OPTIX_ERROR_ABBREVIATED_OPTION,
                     optix_result_error_code(r));
    assert_null(optix_get_string(r, "name"));

    optix_result_free(r);
    optix_free(p);
}

/* BUG-004 / ADR-0002: a later action must not erase an earlier diagnostic. */
static void test_abbreviation_diagnostic_survives_version_action(void **state) {
    (void)state;
    struct optix *p = new_abbreviation_parser();
    struct optix_option *v = optix_add_option(
        p, 0, "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Version", "version");
    optix_option_set_action(v, OPTIX_VERSION);

    const char *argv[] = {"prog", "--nam", "foo", "--version"};
    struct optix_result *r = optix_parse(p, 4, argv);

    assert_int_equal(OPTIX_ERROR_ABBREVIATED_OPTION,
                     optix_result_error_code(r));
    const char *msg = optix_result_error(r);
    assert_non_null(msg);
    assert_contains(msg, "--nam");

    optix_result_free(r);
    optix_free(p);
}

static void test_abbreviation_diagnostic_survives_help_action(void **state) {
    (void)state;
    struct optix *p = new_abbreviation_parser();
    struct optix_option *h = optix_add_option(p, 0, "help", OPTIX_NARGS_0,
                                              OPTIX_TYPE_NONE, "Help", "help");
    optix_option_set_action(h, OPTIX_HELP);

    const char *argv[] = {"prog", "--nam", "foo", "--help"};
    struct optix_result *r = optix_parse(p, 4, argv);

    assert_int_equal(OPTIX_ERROR_ABBREVIATED_OPTION,
                     optix_result_error_code(r));
    const char *msg = optix_result_error(r);
    assert_non_null(msg);
    assert_contains(msg, "--nam");

    optix_result_free(r);
    optix_free(p);
}

static void test_completion_matches_full_names_only(void **state) {
    (void)state;
    struct optix *p = new_abbreviation_parser();
    const char *out[8];
    size_t n = optix_complete_matches(p, "--nam", out, 8);

    assert_int_equal(1, n);
    assert_string_equal("--name", out[0]);

    size_t all = optix_complete_matches(p, NULL, out, 8);
    assert_int_equal(2, all);
    assert_string_equal("--name", out[0]);
    assert_string_equal("--port", out[1]);

    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_unique_abbreviation_warns_and_blocks),
        cmocka_unit_test(test_ambiguous_abbreviation_lists_candidates),
        cmocka_unit_test(test_exact_name_is_unaffected),
        cmocka_unit_test(test_parsing_continues_after_abbreviation),
        cmocka_unit_test(test_no_value_applied_for_abbreviation),
        cmocka_unit_test(test_abbreviation_diagnostic_survives_version_action),
        cmocka_unit_test(test_abbreviation_diagnostic_survives_help_action),
        cmocka_unit_test(test_completion_matches_full_names_only),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
