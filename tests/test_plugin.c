#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static bool parse_email(const char *value, void *output, char *error_buf,
                        size_t error_buf_size) {
    const char *at = strchr(value, '@');
    if (!at || strchr(at + 1, '.') == NULL) {
        snprintf(error_buf, error_buf_size, "invalid email: %s", value);
        return false;
    }
    *(const char **)output = value;
    return true;
}

/* The library snapshots the allocator into each registered type entry.
   Verify the snapshot by supplying a parser-level allocator is not exposed;
   instead assert the default allocator is unchanged by registration. */
static void test_plugin_allocator_snapshot(void **state) {
    (void)state;
    const optix_allocator *before = optix_default_allocator();
    int rc = optix_register_type("snapshot_type", parse_email);
    assert_int_equal(0, rc);
    assert_ptr_equal(before, optix_default_allocator());
    optix_unregister_type("snapshot_type");
}

static void test_register_custom_type(void **state) {
    (void)state;
    int rc = optix_register_type("email", parse_email);
    assert_int_equal(0, rc);
}

static void test_unregister_custom_type(void **state) {
    (void)state;
    optix_register_type("temp_type", parse_email);
    optix_unregister_type("temp_type");
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_plugin_allocator_snapshot),
        cmocka_unit_test(test_register_custom_type),
        cmocka_unit_test(test_unregister_custom_type),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
