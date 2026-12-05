#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

/* Verify translation registration leaves the global allocator untouched. */
static void test_i18n_allocator_snapshot(void **state) {
    (void)state;
    const optix_allocator *before = optix_default_allocator();
    assert_int_equal(0, optix_i18n_set("snapshot", "snapshot_key", "one"));
    assert_ptr_equal(before, optix_default_allocator());
    assert_int_equal(0, optix_i18n_set("snapshot", "snapshot_key", "two"));
}

static void test_set_locale(void **state) {
    (void)state;
    optix_set_locale("es");
    assert_string_equal("es", optix_get_locale());
    optix_set_locale("en");
    assert_string_equal("en", optix_get_locale());
}

static void test_i18n_set_get(void **state) {
    (void)state;
    int rc = optix_i18n_set("fr", OPTIX_MSG_USAGE, "Utilisation");
    assert_int_equal(0, rc);
    rc = optix_i18n_set("fr", OPTIX_MSG_OPTIONS, "Options");
    assert_int_equal(0, rc);
}

static void test_i18n_translate(void **state) {
    (void)state;
    optix_i18n_set("de", OPTIX_MSG_USAGE, "Benutzung");
    optix_set_locale("de");
    const char *val = optix_i18n_get(OPTIX_MSG_USAGE);
    assert_non_null(val);
    assert_string_equal("Benutzung", val);
    optix_set_locale("en");
}

static void test_i18n_fallback(void **state) {
    (void)state;
    optix_set_locale("xx_nonexistent");
    const char *val = optix_i18n_get(OPTIX_MSG_USAGE);
    assert_non_null(val);
    assert_string_equal("usage", val);
}

static void test_i18n_keys_exist(void **state) {
    (void)state;
    const char *keys[] = {
        OPTIX_MSG_HELP,       OPTIX_MSG_USAGE,      OPTIX_MSG_OPTIONS,
        OPTIX_MSG_POSITIONAL, OPTIX_MSG_COMMANDS,   OPTIX_MSG_VERSION,
        OPTIX_MSG_ERROR,      OPTIX_MSG_REQUIRED,   OPTIX_MSG_INVALID,
        OPTIX_MSG_MISSING,    OPTIX_MSG_UNEXPECTED, OPTIX_MSG_CONFLICT};
    for (int i = 0; i < 12; i++) {
        const char *val = optix_i18n_get(keys[i]);
        assert_non_null(val);
        assert_true(strlen(val) > 0);
    }
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_i18n_allocator_snapshot),
        cmocka_unit_test(test_set_locale),
        cmocka_unit_test(test_i18n_set_get),
        cmocka_unit_test(test_i18n_translate),
        cmocka_unit_test(test_i18n_fallback),
        cmocka_unit_test(test_i18n_keys_exist),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
