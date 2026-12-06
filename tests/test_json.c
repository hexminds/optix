#include <cmocka.h>
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define assert_contains(haystack, needle)                                      \
    assert_non_null(strstr((haystack), (needle)))

static char *read_stream(FILE *fp) {
    fflush(fp);
    rewind(fp);

    size_t capacity = 4096;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (!buffer)
        return NULL;

    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (length + 2 > capacity) {
            capacity *= 2;
            char *grown = (char *)realloc(buffer, capacity);
            if (!grown) {
                free(buffer);
                return NULL;
            }
            buffer = grown;
        }
        buffer[length++] = (char)ch;
    }
    buffer[length] = '\0';
    return buffer;
}

static char *export_schema_to_string(struct optix *parser) {
    FILE *fp = tmpfile();
    if (!fp)
        return NULL;
    int rc = optix_export_json_schema(parser, fp);
    char *out = rc == 0 ? read_stream(fp) : NULL;
    fclose(fp);
    return out;
}

static char *export_values_to_string(struct optix_result *result) {
    FILE *fp = tmpfile();
    if (!fp)
        return NULL;
    int rc = optix_export_json_values(result, fp);
    char *out = rc == 0 ? read_stream(fp) : NULL;
    fclose(fp);
    return out;
}

static void test_export_schema_stdout(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test program");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", NULL);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");
    int rc = optix_export_json_schema(parser, stdout);
    assert_int_equal(0, rc);
    optix_free(parser);
}

static void test_export_schema_file(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test program");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    int rc = optix_export_json_schema_file(parser, "test_schema.json");
    assert_int_equal(0, rc);
    optix_free(parser);

    FILE *fp = fopen("test_schema.json", "r");
    assert_non_null(fp);
    char *out = read_stream(fp);
    fclose(fp);
    assert_non_null(out);
    assert_contains(out, "\"program\": \"test\"");
    free(out);
    remove("test_schema.json");
}

static void test_schema_content(void **state) {
    (void)state;
    struct optix *parser = optix_new("myprog", "Demo \"quoted\"");
    optix_set_epilog(parser, "line1\nline2");
    struct optix_option *count = optix_add_option(
        parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count", "count");
    optix_option_set_metavar(count, "NUM");
    optix_option_set_default(count, "3");
    optix_option_set_required(count, true);
    struct optix_option *color = optix_add_option(
        parser, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_ENUM, "Color", "color");
    const char *choices[] = {"red", "blue"};
    optix_option_set_choices(color, choices, 2);
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");
    optix_add_group(parser, "Input", "Input options");
    optix_add_command(parser, "run", "Run the thing", NULL);

    char *out = export_schema_to_string(parser);
    assert_non_null(out);
    assert_contains(out, "\"program\": \"myprog\"");
    assert_contains(out, "\"description\": \"Demo \\\"quoted\\\"\"");
    assert_contains(out, "\"epilog\": \"line1\\nline2\"");
    assert_contains(out, "\"name\": \"count\"");
    assert_contains(out, "\"short\": \"n\"");
    assert_contains(out, "\"type\": \"int\"");
    assert_contains(out, "\"required\": true");
    assert_contains(out, "\"default\": \"3\"");
    assert_contains(out, "\"metavar\": \"NUM\"");
    assert_contains(out, "\"choices\": []");
    assert_contains(out, "\"choices\": [\"red\", \"blue\"]");
    assert_contains(out, "\"name\": null");
    assert_contains(out, "\"dest\": \"input\"");
    assert_contains(out, "\"title\": \"Input\"");
    assert_contains(out, "\"description\": \"Input options\"");
    assert_contains(out, "\"name\": \"run\"");
    assert_contains(out, "\"help\": \"Run the thing\"");
    free(out);
    optix_free(parser);
}

static void test_export_values_file(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");

    const char *argv[] = {"test", "-n", "99"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    assert_non_null(result);
    int rc = optix_export_json_values_file(result, "test_values.json");
    assert_int_equal(0, rc);

    FILE *fp = fopen("test_values.json", "r");
    assert_non_null(fp);
    char *out = read_stream(fp);
    fclose(fp);
    assert_non_null(out);
    assert_contains(out, "\"count\": 99");
    free(out);

    optix_result_free(result);
    optix_free(parser);
    remove("test_values.json");
}

static void test_values_content(void **state) {
    (void)state;
    struct optix *parser = optix_new("myprog", "Test");
    struct optix_option *verbose =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose", "verbose");
    optix_option_set_action(verbose, OPTIX_STORE_TRUE);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");
    optix_add_option(parser, 'r', "ratio", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE,
                     "Ratio", "ratio");
    optix_add_option(parser, 'N', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Name", "name");
    struct optix_option *tag = optix_add_option(
        parser, 't', "tag", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Tag", "tag");
    optix_option_set_action(tag, OPTIX_APPEND);
    struct optix_option *no_color =
        optix_add_option(parser, 'C', "no-color", OPTIX_NARGS_0,
                         OPTIX_TYPE_NONE, "Disable color", "no_color");
    optix_option_set_action(no_color, OPTIX_STORE_FALSE);

    const char *argv[] = {"myprog",  "-v", "-n", "0",  "-r", "0.5", "-N",
                          "a\"b\\c", "-t", "x",  "-t", "y",  "-C"};
    struct optix_result *result =
        optix_parse(parser, (int)(sizeof(argv) / sizeof(argv[0])), argv);
    assert_non_null(result);
    assert_int_equal(OPTIX_OK, optix_result_error_code(result));

    char *out = export_values_to_string(result);
    assert_non_null(out);
    assert_contains(out, "\"verbose\": true");
    assert_contains(out, "\"count\": 0");
    assert_contains(out, "\"ratio\": 0.5");
    assert_contains(out, "\"name\": \"a\\\"b\\\\c\"");
    assert_contains(out, "\"tag\": [\"x\", \"y\"]");
    assert_contains(out, "\"no_color\": false");
    free(out);
    optix_result_free(result);
    optix_free(parser);
}

static void test_export_null_arguments(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    FILE *fp = tmpfile();
    assert_non_null(fp);

    assert_int_equal(-1, optix_export_json_schema(NULL, fp));
    assert_int_equal(-1, optix_export_json_schema(parser, NULL));
    assert_int_equal(-1, optix_export_json_schema_file(parser, NULL));
    assert_int_equal(-1, optix_export_json_values(NULL, fp));
    assert_int_equal(-1, optix_export_json_values_file(NULL, "x.json"));

    fclose(fp);
    optix_free(parser);
}

static void test_export_values(void **state) {
    (void)state;
    struct optix *parser = optix_new("test", "test");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Count", "count");

    const char *argv[] = {"test", "-v", "-n", "42"};
    struct optix_result *result = optix_parse(parser, 4, argv);
    assert_non_null(result);
    int rc = optix_export_json_values(result, stdout);
    assert_int_equal(0, rc);
    optix_result_free(result);
    optix_free(parser);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_export_schema_stdout),
        cmocka_unit_test(test_export_schema_file),
        cmocka_unit_test(test_schema_content),
        cmocka_unit_test(test_export_values),
        cmocka_unit_test(test_export_values_file),
        cmocka_unit_test(test_values_content),
        cmocka_unit_test(test_export_null_arguments),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
