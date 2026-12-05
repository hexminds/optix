/*
 * examples/env_config.c - Environment variable configuration
 *
 * Demonstrates reading option values from environment variables
 * when not specified on the command line.
 *
 * Run:
 *   MYAPP_OUTPUT_DIR=./out MYAPP_VERBOSE=1 ./env_config
 *   ./env_config --output-dir /custom/path
 *   MYAPP_COLOR=blue ./env_config
 */

#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("env_config", "Environment variable demo");

    /* Set prefix for automatic env var lookup */
    optix_set_env_prefix(parser, "MYAPP");

    /* Output directory - checks MYAPP_OUTPUT_DIR */
    struct optix_option *output_dir =
        optix_add_option(parser, 'o', "output-dir", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output directory", "output_dir");
    optix_option_set_env(output_dir, "MYAPP_OUTPUT_DIR");
    optix_option_set_default(output_dir, "./default_output");

    /* Verbose flag - checks MYAPP_VERBOSE */
    struct optix_option *verbose =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Enable verbose output", "verbose");
    optix_option_set_action(verbose, OPTIX_STORE_TRUE);
    optix_option_set_env(verbose, "MYAPP_VERBOSE");

    /* Color scheme - checks MYAPP_COLOR */
    struct optix_option *color =
        optix_add_option(parser, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Color scheme", "color");
    optix_option_set_env(color, "MYAPP_COLOR");
    optix_option_set_default(color, "auto");

    /* Number of threads - checks MYAPP_THREADS */
    struct optix_option *threads =
        optix_add_option(parser, 'j', "threads", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                         "Number of threads", "threads");
    optix_option_set_env(threads, "MYAPP_THREADS");
    optix_option_set_default(threads, "4");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("output_dir: %s\n", optix_get_string(result, "output_dir"));
    printf("verbose:    %s\n",
           optix_get_bool(result, "verbose") ? "true" : "false");
    printf("color:      %s\n", optix_get_string(result, "color"));
    printf("threads:    %d\n", optix_get_int(result, "threads"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
