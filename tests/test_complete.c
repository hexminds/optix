/* Dedicated coverage for FR-023: shell completion script generation. */

#include <cmocka.h>

/* cmocka has no substring assertion; strstr + assert_non_null keeps
   the failure message tied to the source line. */
#define assert_contains(haystack, needle)                                      \
    assert_non_null(strstr((haystack), (needle)))

#include <optix/optix.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#define OPTIX_TEST_DUP _dup
#define OPTIX_TEST_DUP2 _dup2
#define OPTIX_TEST_FILENO _fileno
#define OPTIX_TEST_CLOSE _close
#else
#include <unistd.h>
#define OPTIX_TEST_DUP dup
#define OPTIX_TEST_DUP2 dup2
#define OPTIX_TEST_FILENO fileno
#define OPTIX_TEST_CLOSE close
#endif

typedef void (*completion_fn)(struct optix *, int, const char **);

static char *capture_completion(completion_fn fn, struct optix *parser) {
    fflush(stdout);
    int saved = OPTIX_TEST_DUP(OPTIX_TEST_FILENO(stdout));
    FILE *tmp = tmpfile();
    if (saved < 0 || !tmp) {
        if (tmp)
            fclose(tmp);
        return NULL;
    }

    OPTIX_TEST_DUP2(OPTIX_TEST_FILENO(tmp), OPTIX_TEST_FILENO(stdout));
    fn(parser, 0, NULL);
    fflush(stdout);
    OPTIX_TEST_DUP2(saved, OPTIX_TEST_FILENO(stdout));
    OPTIX_TEST_CLOSE(saved);
    rewind(tmp);

    size_t capacity = 4096;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (!buffer) {
        fclose(tmp);
        return NULL;
    }

    int ch;
    while ((ch = fgetc(tmp)) != EOF) {
        if (length + 2 > capacity) {
            capacity *= 2;
            char *grown = (char *)realloc(buffer, capacity);
            if (!grown) {
                free(buffer);
                fclose(tmp);
                return NULL;
            }
            buffer = grown;
        }
        buffer[length++] = (char)ch;
    }
    buffer[length] = '\0';
    fclose(tmp);
    return buffer;
}

static struct optix *new_completion_parser(void) {
    struct optix *parser = optix_new("my-tool", "completion test");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    return parser;
}

static void test_bash_completion(void **state) {
    (void)state;
    struct optix *parser = new_completion_parser();
    char *out = capture_completion(optix_complete_bash, parser);
    assert_non_null(out);
    assert_contains(out, "# bash completion for my-tool");
    assert_contains(out, "_optix_my_tool()");
    assert_contains(out, "--verbose");
    assert_contains(out, "-o");
    assert_contains(out, "compgen -W");
    free(out);
    optix_free(parser);
}

static void test_zsh_completion(void **state) {
    (void)state;
    struct optix *parser = new_completion_parser();
    char *out = capture_completion(optix_complete_zsh, parser);
    assert_non_null(out);
    assert_contains(out, "#compdef my-tool");
    assert_contains(out, "_optix_my_tool()");
    assert_contains(out, "--output");
    assert_contains(out, "_describe 'command' words");
    free(out);
    optix_free(parser);
}

static void test_fish_completion(void **state) {
    (void)state;
    struct optix *parser = new_completion_parser();
    char *out = capture_completion(optix_complete_fish, parser);
    assert_non_null(out);
    assert_contains(out, "complete -c 'my-tool'");
    assert_contains(out, "-l 'verbose'");
    assert_contains(out, "-l 'output'");
    free(out);
    optix_free(parser);
}

static void test_powershell_completion(void **state) {
    (void)state;
    struct optix *parser = new_completion_parser();
    char *out = capture_completion(optix_complete_powershell, parser);
    assert_non_null(out);
    assert_contains(out, "Register-ArgumentCompleter -Native -CommandName");
    assert_contains(out, "--verbose");
    assert_contains(out, "--output");
    free(out);
    optix_free(parser);
}

static void test_null_parser_is_safe(void **state) {
    (void)state;
    /* Every generator returns early on NULL; none may dereference it. */
    optix_complete_bash(NULL, 0, NULL);
    optix_complete_zsh(NULL, 0, NULL);
    optix_complete_fish(NULL, 0, NULL);
    optix_complete_powershell(NULL, 0, NULL);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_bash_completion),
        cmocka_unit_test(test_zsh_completion),
        cmocka_unit_test(test_fish_completion),
        cmocka_unit_test(test_powershell_completion),
        cmocka_unit_test(test_null_parser_is_safe),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
