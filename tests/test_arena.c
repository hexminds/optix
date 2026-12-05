#include <cmocka.h>
#include <optix/optix.h>

#include <stddef.h>
#include <string.h>

typedef struct arena_counter {
    const optix_allocator *target;
    int allocs;
} arena_counter;

static void *counting_alloc(size_t size, void *data) {
    arena_counter *counter = (arena_counter *)data;
    counter->allocs++;
    return counter->target->alloc(size, counter->target->user_data);
}

static void counting_free(void *ptr, void *data) {
    arena_counter *counter = (arena_counter *)data;
    counter->target->free(ptr, counter->target->user_data);
}

static void test_arena_routes_parser_and_parse(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    optix_arena *arena = optix_arena_create(4096);
    assert_non_null(arena);

    const optix_allocator *view = optix_arena_allocator(arena);
    assert_non_null(view);
    assert_non_null(view->alloc);
    assert_non_null(view->free);

    arena_counter counter = {view, 0};
    optix_allocator counted = {counting_alloc, counting_free, &counter};
    optix_set_default_allocator(&counted);

    size_t before = optix_arena_bytes_used(arena);
    struct optix *p = optix_new("arena", "Arena demo");
    assert_non_null(p);
    optix_add_option(p, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, NULL,
                     "name");

    const char *argv[] = {"arena", "--name", "value"};
    struct optix_result *r = optix_parse(p, 3, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("value", optix_get_string(r, "name"));
    assert_true(counter.allocs > 0);
    assert_true(optix_arena_bytes_used(arena) > before);

    optix_result_free(r);
    optix_free(p);
    optix_set_default_allocator(&original);
    optix_arena_destroy(arena);
}

static void test_arena_reset_reuses_blocks(void **state) {
    (void)state;
    optix_arena *arena = optix_arena_create(1024);
    assert_non_null(arena);

    const optix_allocator *view = optix_arena_allocator(arena);
    void *first = view->alloc(64, view->user_data);
    assert_non_null(first);
    memset(first, 0x5a, 64);
    size_t used = optix_arena_bytes_used(arena);
    assert_true(used >= 64);

    optix_arena_reset(arena);
    assert_int_equal(0, optix_arena_bytes_used(arena));

    void *second = view->alloc(64, view->user_data);
    assert_non_null(second);
    assert_int_equal((int)used, (int)optix_arena_bytes_used(arena));
    optix_arena_destroy(arena);
}

static void test_arena_zero_and_large_allocations(void **state) {
    (void)state;
    optix_arena *arena = optix_arena_create(128);
    assert_non_null(arena);

    const optix_allocator *view = optix_arena_allocator(arena);
    void *zero = view->alloc(0, view->user_data);
    assert_non_null(zero);

    void *large = view->alloc(4096, view->user_data);
    assert_non_null(large);
    memset(large, 0, 4096);
    assert_true(optix_arena_bytes_used(arena) >= 4096);

    optix_arena_destroy(arena);
}

static void test_arena_null_handles(void **state) {
    (void)state;
    assert_null(optix_arena_allocator(NULL));
    assert_int_equal(0, optix_arena_bytes_used(NULL));
    optix_arena_reset(NULL);
    optix_arena_destroy(NULL);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_arena_routes_parser_and_parse),
        cmocka_unit_test(test_arena_reset_reuses_blocks),
        cmocka_unit_test(test_arena_zero_and_large_allocations),
        cmocka_unit_test(test_arena_null_handles),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
