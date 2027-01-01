// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/* Dedicated coverage for FR-024: UTF-8 string handling. */

#include <cmocka.h>

#include <optix/optix_unicode.h>

#include <stdio.h>

/* optix_utf8_strlen counts well-formed Unicode codepoints. Malformed bytes
   and truncated sequences are skipped rather than counted. It is used for
   help-text sizing and does not implement East Asian display-width semantics.
 */

static void test_empty_and_ascii(void **state) {
    (void)state;
    assert_int_equal(0, optix_utf8_strlen(""));
    assert_int_equal(5, optix_utf8_strlen("hello"));
    assert_int_equal(5, optix_utf8_strlen("a b c"));
}

static void test_two_byte_sequences(void **state) {
    (void)state;
    /* "café": the accented character is one codepoint. */
    assert_int_equal(4, optix_utf8_strlen("caf\xC3\xA9"));
}

static void test_three_byte_sequences(void **state) {
    (void)state;
    /* Two CJK ideographs, each encoded in three bytes. */
    assert_int_equal(2, optix_utf8_strlen("\xE4\xB8\xAD\xE6\x96\x87"));
    assert_int_equal(2, optix_utf8_strlen("a\xE4\xB8\xAD"));
}

static void test_four_byte_sequences(void **state) {
    (void)state;
    /* One supplementary-plane codepoint (U+1F642). */
    assert_int_equal(1, optix_utf8_strlen("\xF0\x9F\x99\x82"));
}

static void test_invalid_sequences(void **state) {
    (void)state;
    assert_int_equal(0, optix_utf8_strlen("\xFF"));
    /* A stray continuation byte and a truncated sequence are skipped. */
    assert_int_equal(0, optix_utf8_strlen("\x80\xE4\xB8"));
    assert_int_equal(0, optix_utf8_strlen(NULL));
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_empty_and_ascii),
        cmocka_unit_test(test_two_byte_sequences),
        cmocka_unit_test(test_three_byte_sequences),
        cmocka_unit_test(test_four_byte_sequences),
        cmocka_unit_test(test_invalid_sequences),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
