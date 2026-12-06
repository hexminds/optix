/*
 * examples/cpp_basic.cpp - C++ basic usage
 *
 * Demonstrates using the optix library from C++ code.
 * The library's C API works seamlessly with C++.
 *
 * Build:
 *   g++ -o cpp_basic cpp_basic.cpp -I../include -L../build -loptix
 *
 * Run:
 *   ./cpp_basic --name Alice --count 5
 *   ./cpp_basic --help
 */

#include <iostream>
#include <optix/optix.h>
#include <string>

int main(int argc, const char **argv) {
    /* Create parser */
    struct optix *parser = optix_new("cpp_basic", "C++ basic usage example");

    /* Add options */
    struct optix_option *name_opt =
        optix_add_option(parser, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Your name", "name");
    optix_option_set_default(name_opt, "World");

    optix_add_option(parser, 'c', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Repeat count", "count");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", "verbose");

    /* Add positional */
    optix_add_positional(parser, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                         "Optional message", "message");

    /* Parse */
    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        std::cerr << "Error: " << optix_result_error(result) << std::endl;
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    /* Access values using C++ */
    std::string name = optix_get_string(result, "name")
                           ? optix_get_string(result, "name")
                           : "World";
    int count = optix_get_int(result, "count");
    bool verbose = optix_get_bool(result, "verbose");
    const char *msg = optix_get_string(result, "message");

    std::cout << "Hello, " << name << "!" << std::endl;
    std::cout << "Repeating " << count << " times:" << std::endl;
    for (int i = 0; i < count; i++) {
        if (verbose) {
            std::cout << "  [" << (i + 1) << "] ";
        }
        if (msg) {
            std::cout << msg << std::endl;
        } else {
            std::cout << "Hello, " << name << "!" << std::endl;
        }
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
