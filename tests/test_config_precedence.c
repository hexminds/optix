#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENV_NAME "OPTIX_TC016_OUT"

static int alloc_count = 0;
static int free_count = 0;

static void *counting_alloc(size_t size, void *data) {
    (void)data;
    alloc_count++;
    return malloc(size);
}

static void counting_free(void *ptr, void *data) {
    (void)data;
    if (ptr) {
        free_count++;
        free(ptr);
    }
}

static void write_config(const char *path, const char *line) {
    FILE *f = fopen(path, "w");
    assert_non_null(f);
    fputs(line, f);
    fclose(f);
}

static void set_env_value(const char *name, const char *value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void unset_env_value(const char *name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

static const char *lazy_value(void *user_data) {
    return (const char *)user_data;
}

static struct optix *make_parser(const char *declared, const char *lazy) {
    struct optix *parser = optix_new("test", "test");
    assert_non_null(parser);
    struct optix_option *opt =
        optix_add_option(parser, 'o', "out", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Out", "out");
    assert_non_null(opt);
    if (declared)
        optix_option_set_default(opt, declared);
    if (lazy)
        optix_option_set_lazy_default(opt, lazy_value, (void *)lazy);
    optix_option_set_env(opt, ENV_NAME);
    return parser;
}

static void assert_out(struct optix *parser, int argc, const char **argv,
                       const char *expected) {
    struct optix_result *result = optix_parse(parser, argc, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_string_equal(expected, optix_get_string(result, "out"));
    optix_result_free(result);
}

static char *slurp(const char *path) {
    static char buffer[8192];
    FILE *f = fopen(path, "rb");
    assert_non_null(f);
    size_t n = fread(buffer, 1, sizeof(buffer) - 1, f);
    buffer[n] = '\0';
    fclose(f);
    return buffer;
}

/* Environment outranks the config file, which outranks the lazy default. */
static void test_environment_outranks_config_and_lazy(void **state) {
    (void)state;
    const char *cfg = "test_precedence_env.conf";
    write_config(cfg, "out=from-config\n");
    set_env_value(ENV_NAME, "from-env");

    struct optix *parser = make_parser("from-declared", "from-lazy");
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-env");

    unset_env_value(ENV_NAME);
    optix_free(parser);
    remove(cfg);
}

/* The config file outranks a lazy default: Q-3 under ADR-0006. */
static void test_config_outranks_lazy(void **state) {
    (void)state;
    const char *cfg = "test_precedence_lazy.conf";
    write_config(cfg, "out=from-config\n");
    unset_env_value(ENV_NAME);

    struct optix *parser = make_parser("from-declared", "from-lazy");
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-config");

    optix_free(parser);
    remove(cfg);
}

/* With no lazy default the config value already won; keep that reading. */
static void test_config_outranks_declared(void **state) {
    (void)state;
    const char *cfg = "test_precedence_declared.conf";
    write_config(cfg, "out=from-config\n");
    unset_env_value(ENV_NAME);

    struct optix *parser = make_parser("from-declared", NULL);
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-config");

    optix_free(parser);
    remove(cfg);
}

/* A lazy default outranks the declared default when no other source is set. */
static void test_lazy_outranks_declared(void **state) {
    (void)state;
    unset_env_value(ENV_NAME);

    struct optix *parser = make_parser("from-declared", "from-lazy");

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-lazy");

    optix_free(parser);
}

/* The declared default is the last resort. */
static void test_declared_alone(void **state) {
    (void)state;
    unset_env_value(ENV_NAME);

    struct optix *parser = make_parser("from-declared", NULL);

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-declared");

    optix_free(parser);
}

/* A token still outranks the environment value. */
static void test_token_outranks_environment(void **state) {
    (void)state;
    const char *cfg = "test_precedence_token.conf";
    write_config(cfg, "out=from-config\n");
    set_env_value(ENV_NAME, "from-env");

    struct optix *parser = make_parser("from-declared", "from-lazy");
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));

    const char *argv[] = {"test", "-o", "from-token"};
    assert_out(parser, 3, argv, "from-token");

    unset_env_value(ENV_NAME);
    optix_free(parser);
    remove(cfg);
}

/* Two sequential loads keep the last file's value for the same key. */
static void test_second_config_wins(void **state) {
    (void)state;
    const char *first = "test_precedence_first.conf";
    const char *second = "test_precedence_second.conf";
    write_config(first, "out=from-first\n");
    write_config(second, "out=from-second\n");
    unset_env_value(ENV_NAME);

    struct optix *parser = make_parser("from-declared", "from-lazy");
    assert_int_equal(OPTIX_OK, optix_load_config(parser, first));
    assert_int_equal(OPTIX_OK, optix_load_config(parser, second));

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-second");

    optix_free(parser);
    remove(first);
    remove(second);
}

/* A key that matches no destination is ignored and changes nothing. */
static void test_unmatched_key_inert(void **state) {
    (void)state;
    const char *cfg = "test_precedence_inert.conf";
    write_config(cfg, "missing=whatever\n");
    unset_env_value(ENV_NAME);

    struct optix *parser = make_parser("from-declared", "from-lazy");
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-lazy");

    optix_free(parser);
    remove(cfg);
}

/* Config keys match options only: a positional destination is untouched. */
static void test_config_ignores_positional_dest(void **state) {
    (void)state;
    const char *cfg = "test_precedence_positional.conf";
    write_config(cfg, "pos=from-config\n");
    unset_env_value(ENV_NAME);

    struct optix *parser = optix_new("test", "test");
    struct optix_option *pos = optix_add_positional(
        parser, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING, "Pos", "pos");
    assert_non_null(pos);
    optix_option_set_default(pos, "pos-declared");
    optix_option_set_lazy_default(pos, lazy_value, (void *)"pos-lazy");

    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));
    assert_string_equal("pos-lazy", optix_get_string(result, "pos"));

    optix_result_free(result);
    optix_free(parser);
    remove(cfg);
}

/* A config load no longer overwrites the declared default the schema reports. */
static void test_json_schema_keeps_declared_default(void **state) {
    (void)state;
    const char *cfg = "test_precedence_schema.conf";
    const char *json = "test_precedence_schema.json";
    write_config(cfg, "out=from-config\n");
    unset_env_value(ENV_NAME);

    struct optix *parser = make_parser("from-declared", "from-lazy");
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));
    assert_int_equal(0, optix_export_json_schema_file(parser, json));

    const char *body = slurp(json);
    assert_non_null(strstr(body, "from-declared"));
    assert_null(strstr(body, "from-config"));

    optix_free(parser);
    remove(cfg);
    remove(json);
}

/* The config slot is owned by the parser: every allocation is returned. */
static void test_config_value_released_with_parser(void **state) {
    (void)state;
    const char *cfg = "test_precedence_ownership.conf";
    write_config(cfg, "out=from-config\n");
    unset_env_value(ENV_NAME);

    optix_allocator original = *optix_default_allocator();
    static optix_allocator counting = {counting_alloc, counting_free, NULL};
    optix_set_default_allocator(&counting);
    alloc_count = 0;
    free_count = 0;

    struct optix *parser = optix_new("test", "test");
    assert_non_null(parser);
    struct optix_option *opt =
        optix_add_option(parser, 'o', "out", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Out", "out");
    assert_non_null(opt);
    optix_option_set_default(opt, "from-declared");
    optix_option_set_lazy_default(opt, lazy_value, (void *)"from-lazy");
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));
    /* A second load frees the first copy before storing the replacement. */
    assert_int_equal(OPTIX_OK, optix_load_config(parser, cfg));

    const char *argv[] = {"test"};
    assert_out(parser, 1, argv, "from-config");

    optix_free(parser);
    optix_set_default_allocator(&original);
    assert_int_equal(alloc_count, free_count);
    assert_true(alloc_count > 0);

    remove(cfg);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_environment_outranks_config_and_lazy),
        cmocka_unit_test(test_config_outranks_lazy),
        cmocka_unit_test(test_config_outranks_declared),
        cmocka_unit_test(test_lazy_outranks_declared),
        cmocka_unit_test(test_declared_alone),
        cmocka_unit_test(test_token_outranks_environment),
        cmocka_unit_test(test_second_config_wins),
        cmocka_unit_test(test_unmatched_key_inert),
        cmocka_unit_test(test_config_ignores_positional_dest),
        cmocka_unit_test(test_json_schema_keeps_declared_default),
        cmocka_unit_test(test_config_value_released_with_parser),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
