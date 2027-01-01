// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include <cmocka.h>
#include <optix/optix.h>

#include "../src/optix_internal.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define TRACKER_CAPACITY 256

typedef struct {
    int allocs;
    int frees;
    size_t bytes;
    void *live[TRACKER_CAPACITY];
    size_t live_count;
} tracker;

static void tracker_init(tracker *t) { memset(t, 0, sizeof(*t)); }

static void tracker_reset_counts(tracker *t) {
    t->allocs = 0;
    t->frees = 0;
    t->bytes = 0;
}

static bool tracker_contains(const tracker *t, const void *ptr) {
    if (!t || !ptr)
        return false;
    for (size_t i = 0; i < t->live_count; i++) {
        if (t->live[i] == ptr)
            return true;
    }
    return false;
}

static void *tracked_alloc(size_t size, void *data) {
    tracker *t = (tracker *)data;
    void *ptr = malloc(size ? size : 1);
    if (!ptr)
        return NULL;
    t->allocs++;
    t->bytes += size;
    if (t->live_count < TRACKER_CAPACITY) {
        t->live[t->live_count++] = ptr;
    }
    return ptr;
}

static void tracked_free(void *ptr, void *data) {
    tracker *t = (tracker *)data;
    if (!ptr)
        return;
    t->frees++;
    for (size_t i = 0; i < t->live_count; i++) {
        if (t->live[i] == ptr) {
            t->live[i] = t->live[--t->live_count];
            break;
        }
    }
    free(ptr);
}

typedef struct {
    struct optix *parent;
    struct optix *child;
    tracker parent_tracker;
    tracker child_tracker;
    optix_allocator parent_alloc;
    optix_allocator child_alloc;
} scenario;

static void scenario_init(scenario *s, bool mixed,
                          optix_allocator *saved_default) {
    tracker_init(&s->parent_tracker);
    tracker_init(&s->child_tracker);

    s->parent_alloc.alloc = tracked_alloc;
    s->parent_alloc.free = tracked_free;
    s->parent_alloc.user_data = &s->parent_tracker;
    s->child_alloc.alloc = tracked_alloc;
    s->child_alloc.free = tracked_free;
    s->child_alloc.user_data = &s->child_tracker;

    *saved_default = *optix_default_allocator();

    optix_set_default_allocator(&s->parent_alloc);
    s->parent = optix_new("tool", NULL);
    assert_non_null(s->parent);
    struct optix_command *cmd = optix_add_command(s->parent, "run", NULL, NULL);
    assert_non_null(cmd);
    s->child = optix_command_get_parser(cmd);
    assert_non_null(s->child);

    if (mixed) {
        optix_free(s->child);
        optix_set_default_allocator(&s->child_alloc);
        s->child = optix_new("run", NULL);
        assert_non_null(s->child);
        cmd->parser = s->child;
    }

    struct optix_option *name = optix_add_option(
        s->child, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name", "name");
    assert_non_null(name);
    struct optix_option *tag = optix_add_option(
        s->child, 0, "tag", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Tag", "tag");
    assert_non_null(tag);
    optix_option_set_action(tag, OPTIX_APPEND);

    optix_set_default_allocator(saved_default);
    tracker_reset_counts(&s->parent_tracker);
    tracker_reset_counts(&s->child_tracker);
}

static void scenario_cleanup(scenario *s) { optix_free(s->parent); }

static void test_subcommand_matching_allocator_transfers_values(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    scenario matching;
    scenario baseline;

    scenario_init(&matching, false, &original);
    scenario_init(&baseline, true, &original);

    static const char *argv[] = {"tool",  "run", "--name", "alpha",
                                 "--tag", "a",   "--tag",  "b"};
    const int argc = (int)(sizeof(argv) / sizeof(argv[0]));

    struct optix_result *rm = optix_parse(matching.parent, argc, argv);
    assert_non_null(rm);
    assert_int_equal(OPTIX_OK, optix_result_error_code(rm));
    assert_string_equal("alpha", optix_get_string(rm, "name"));
    assert_int_equal(2, optix_get_count(rm, "tag"));
    assert_string_equal("a", optix_get_string_at(rm, "tag", 0));
    assert_string_equal("b", optix_get_string_at(rm, "tag", 1));
    const int matching_allocs =
        matching.parent_tracker.allocs + matching.child_tracker.allocs;

    struct optix_result *rb = optix_parse(baseline.parent, argc, argv);
    assert_non_null(rb);
    assert_int_equal(OPTIX_OK, optix_result_error_code(rb));
    const int baseline_allocs =
        baseline.parent_tracker.allocs + baseline.child_tracker.allocs;

    /* Three transferred values avoid at least a key and a string/array. */
    assert_true(baseline_allocs >= matching_allocs + 2);

    optix_result_free(rm);
    optix_result_free(rb);
    scenario_cleanup(&matching);
    scenario_cleanup(&baseline);
    optix_set_default_allocator(&original);
}

static void test_subcommand_mixed_allocators_keep_deep_copy(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    scenario s;
    scenario_init(&s, true, &original);

    static const char *argv[] = {"tool",  "run", "--name", "alpha",
                                 "--tag", "a",   "--tag",  "b"};
    const int argc = (int)(sizeof(argv) / sizeof(argv[0]));

    struct optix_result *r = optix_parse(s.parent, argc, argv);
    assert_non_null(r);
    assert_int_equal(OPTIX_OK, optix_result_error_code(r));
    assert_string_equal("alpha", optix_get_string(r, "name"));
    assert_int_equal(2, optix_get_count(r, "tag"));

    const char *name = optix_get_string(r, "name");
    const char *tag_a = optix_get_string_at(r, "tag", 0);
    const char *tag_b = optix_get_string_at(r, "tag", 1);
    assert_true(tracker_contains(&s.parent_tracker, name));
    assert_true(tracker_contains(&s.parent_tracker, tag_a));
    assert_true(tracker_contains(&s.parent_tracker, tag_b));
    assert_false(tracker_contains(&s.child_tracker, name));
    assert_false(tracker_contains(&s.child_tracker, tag_a));
    assert_false(tracker_contains(&s.child_tracker, tag_b));

    optix_result_free(r);
    scenario_cleanup(&s);
    optix_set_default_allocator(&original);
}

static void test_subcommand_transfer_preserves_diagnostic(void **state) {
    (void)state;
    optix_allocator original = *optix_default_allocator();
    scenario s;
    scenario_init(&s, false, &original);

    struct optix_option *parent_name = optix_add_option(
        s.parent, 0, "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name", "name");
    assert_non_null(parent_name);
    struct optix_option *verbose =
        optix_add_option(s.child, 0, "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    assert_non_null(verbose);

    static const char *argv[] = {"tool",   "--name", "parent", "run",
                                 "--name", "child",  "--verb"};
    const int argc = (int)(sizeof(argv) / sizeof(argv[0]));

    struct optix_result *r = optix_parse(s.parent, argc, argv);
    assert_non_null(r);
    assert_string_equal("child", optix_get_string(r, "name"));
    assert_int_equal(OPTIX_ERROR_ABBREVIATED_OPTION,
                     optix_result_error_code(r));

    optix_result_free(r);
    scenario_cleanup(&s);
    optix_set_default_allocator(&original);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_subcommand_matching_allocator_transfers_values),
        cmocka_unit_test(test_subcommand_mixed_allocators_keep_deep_copy),
        cmocka_unit_test(test_subcommand_transfer_preserves_diagnostic),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
