// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <locale.h>
#include <optix/optix.h>
#include <stdlib.h>
#include <string.h>

/* A single required positional, the `basic` shape. */
static struct optix *make_single_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File", "file");
    return p;
}

/* A greedy positional list plus one declared short option. */
static struct optix *make_greedy_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 't', "tag", OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                     "Tag", "tag");
    optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Files",
                         "files");
    return p;
}

/* No positional slot at all, so a numeric token has nowhere to go. */
static struct optix *make_option_only_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    return p;
}

/* The digit is a declared option, so the option reading must win. */
static struct optix *make_digit_option_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *five = optix_add_option(
        p, '5', "five", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Five", "five");
    optix_option_set_action(five, OPTIX_STORE_TRUE);
    optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING, "File",
                         "file");
    return p;
}

/* A required option plus a positional, the option-value ordering case. */
static struct optix *make_output_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output", "output");
    optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File", "file");
    return p;
}

/* An optional positional, which must consume numerics but skip real options. */
static struct optix *make_optional_positional_parser(void) {
    struct optix *p = optix_new("prog", NULL);
    struct optix_option *tag = optix_add_option(p, 't', "tag", OPTIX_NARGS_0,
                                                OPTIX_TYPE_NONE, "Tag", "tag");
    optix_option_set_action(tag, OPTIX_STORE_TRUE);
    optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING, "Amount",
                         "amount");
    return p;
}

static void test_negative_integer_is_positional(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-5"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-5", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_negative_decimal_is_positional(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-0.5"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-0.5", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_negative_leading_dot_is_positional(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-.5"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-.5", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_negative_exponent_is_positional(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-1e3"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-1e3", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

/* INV-07: number reading must not depend on LC_NUMERIC. Under a comma-decimal
 * locale (de_DE, fr_FR, ...) strtod stops at the '.', so a strtod-based probe
 * would misread '-1.5' as an option cluster. The grammar now compares ASCII
 * bytes only, so the token must still land in the positional slot. The case is
 * skipped when no comma-decimal locale is installed on the host. */
static void test_negative_decimal_locale_independent(void **state) {
    (void)state;

    const char *candidates[] = {
        "de_DE.UTF-8",         "de_DE.utf8", "de_DE",
        "fr_FR.UTF-8",         "fr_FR.utf8", "fr_FR",
        "German_Germany.1252", "de-DE",      "fr-FR",
        "French_France.1252",
    };

    char original[128];
    const char *current = setlocale(LC_NUMERIC, NULL);
    if (current == NULL)
        current = "C";
    strncpy(original, current, sizeof(original) - 1);
    original[sizeof(original) - 1] = '\0';

    const char *chosen = NULL;
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        chosen = setlocale(LC_NUMERIC, candidates[i]);
        if (chosen != NULL)
            break;
    }

    if (chosen == NULL) {
        setlocale(LC_NUMERIC, original);
        skip();
    }

    /* Prove the locale took effect: a comma decimal point leaves the '.'
     * unconsumed, which is exactly the condition that fooled the old probe. */
    char *end = NULL;
    (void)strtod("-1.5", &end);
    assert_non_null(end);
    assert_true(end[0] != '\0');

    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-1.5"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-1.5", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);

    setlocale(LC_NUMERIC, original);
}

static void test_declared_digit_option_wins(void **state) {
    (void)state;
    struct optix *p = make_digit_option_parser();
    const char *argv[] = {"prog", "-5"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_true(optix_get_bool(r, "five"));
    assert_false(optix_was_given(r, "file"));
    assert_null(optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_unknown_letter_still_rejected(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-q"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_UNKNOWN, optix_result_error_code(r));
    assert_non_null(strstr(optix_result_error(r), "-q"));
    assert_null(optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_mixed_token_still_rejected(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-5x"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_UNKNOWN, optix_result_error_code(r));
    assert_null(optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_inf_stays_unknown(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "-inf"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_UNKNOWN, optix_result_error_code(r));
    assert_null(optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_negative_without_slot_diagnosed(void **state) {
    (void)state;
    struct optix *p = make_option_only_parser();
    const char *argv[] = {"prog", "-5"};
    struct optix_result *r = optix_parse(p, 2, argv);
    assert_int_equal(OPTIX_ERROR_UNEXPECTED_ARGUMENT,
                     optix_result_error_code(r));
    assert_string_equal("unexpected positional argument",
                        optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
}

static void test_greedy_collects_negatives(void **state) {
    (void)state;
    struct optix *p = make_greedy_parser();
    const char *argv[] = {"prog", "a", "-5", "b"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_int_equal(3, (int)optix_get_count(r, "files"));
    assert_string_equal("a", optix_get_string_at(r, "files", 0));
    assert_string_equal("-5", optix_get_string_at(r, "files", 1));
    assert_string_equal("b", optix_get_string_at(r, "files", 2));
    optix_result_free(r);
    optix_free(p);
}

static void test_optional_positional_boundary(void **state) {
    (void)state;
    struct optix *p = make_optional_positional_parser();

    {
        const char *argv[] = {"prog", "-5"};
        struct optix_result *r = optix_parse(p, 2, argv);
        assert_int_equal(OPTIX_OK, optix_result_error_code(r));
        assert_true(optix_was_given(r, "amount"));
        assert_string_equal("-5", optix_get_string(r, "amount"));
        optix_result_free(r);
    }

    {
        const char *argv[] = {"prog", "-t"};
        struct optix_result *r = optix_parse(p, 2, argv);
        assert_int_equal(OPTIX_OK, optix_result_error_code(r));
        assert_true(optix_get_bool(r, "tag"));
        assert_false(optix_was_given(r, "amount"));
        assert_null(optix_get_string(r, "amount"));
        optix_result_free(r);
    }

    optix_free(p);
}

static void test_dashdash_still_positional(void **state) {
    (void)state;
    struct optix *p = make_single_parser();
    const char *argv[] = {"prog", "--", "-5"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-5", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

static void test_option_value_still_consumed(void **state) {
    (void)state;
    struct optix *p = make_output_parser();
    const char *argv[] = {"prog", "-o", "-5", "x"};
    struct optix_result *r = optix_parse(p, 4, argv);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("-5", optix_get_string(r, "output"));
    assert_string_equal("x", optix_get_string(r, "file"));
    optix_result_free(r);
    optix_free(p);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_negative_integer_is_positional),
        cmocka_unit_test(test_negative_decimal_is_positional),
        cmocka_unit_test(test_negative_leading_dot_is_positional),
        cmocka_unit_test(test_negative_exponent_is_positional),
        cmocka_unit_test(test_negative_decimal_locale_independent),
        cmocka_unit_test(test_declared_digit_option_wins),
        cmocka_unit_test(test_unknown_letter_still_rejected),
        cmocka_unit_test(test_mixed_token_still_rejected),
        cmocka_unit_test(test_inf_stays_unknown),
        cmocka_unit_test(test_negative_without_slot_diagnosed),
        cmocka_unit_test(test_greedy_collects_negatives),
        cmocka_unit_test(test_optional_positional_boundary),
        cmocka_unit_test(test_dashdash_still_positional),
        cmocka_unit_test(test_option_value_still_consumed),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
