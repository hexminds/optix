/* Demonstrates ADR-0002: abbreviated options warn and block execution, while
 * completion suggests only the full option names that are safe to use. */

#include <optix/optix.h>

#include <stdio.h>
#include <string.h>

int main(int argc, const char **argv) {
    struct optix *p =
        optix_new("complete-demo", "Completion and abbreviation warning demo");
    optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                     "name");
    optix_add_option(p, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port",
                     "port");
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose", "verbose");
    optix_add_option(p, 0, "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Version",
                     "version");

    if (argc > 1 && strcmp(argv[1], "--completion") == 0) {
        const char *prefix = argc > 2 ? argv[2] : NULL;
        const char *matches[16];
        size_t count = optix_complete_matches(p, prefix, matches, 16);
        for (size_t i = 0; i < count; i++) {
            printf("%s\n", matches[i]);
        }
        optix_free(p);
        return 0;
    }

    struct optix_result *r = optix_parse(p, argc, argv);
    int code = optix_result_error_code(r);
    if (code != OPTIX_OK) {
        fprintf(stderr, "error: %s\n", optix_result_error(r));
        optix_result_free(r);
        optix_free(p);
        return 2;
    }

    const char *name = optix_get_string(r, "name");
    printf("name=%s\n", name ? name : "(unset)");
    printf("port=%d\n", optix_get_int(r, "port"));
    optix_result_free(r);
    optix_free(p);
    return 0;
}
