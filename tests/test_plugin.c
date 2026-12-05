#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>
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

static int allocator_tag_mismatch = 0;

static void *tag_alloc(size_t size, void *data) {
    unsigned char *block = (unsigned char *)malloc(size + 1);
    if (!block)
        return NULL;
    block[0] = *(unsigned char *)data;
    return block + 1;
}

static void tag_free(void *ptr, void *data) {
    if (!ptr)
        return;
    unsigned char *block = (unsigned char *)ptr - 1;
    if (block[0] != *(unsigned char *)data)
        allocator_tag_mismatch = 1;
    free(block);
}

/* A registered type keeps the allocator captured at registration time:
   re-registering after a default swap must still free with the original one. */
static void test_plugin_allocator_snapshot(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    static unsigned char tag_a = 'A';
    static unsigned char tag_b = 'B';
    optix_allocator a = {tag_alloc, tag_free, &tag_a};
    optix_allocator b = {tag_alloc, tag_free, &tag_b};

    allocator_tag_mismatch = 0;
    optix_set_default_allocator(&a);
    assert_int_equal(0, optix_register_type("snapshot_type", parse_email));

    optix_set_default_allocator(&b);
    assert_int_equal(0, optix_register_type("snapshot_type", parse_email));
    assert_int_equal(0, allocator_tag_mismatch);

    optix_unregister_type("snapshot_type");
    optix_set_default_allocator(&original);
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
