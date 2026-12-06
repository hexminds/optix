/* Dedicated coverage for FR-025: the C++20 wrapper. */

#include <optix/optix.hpp>

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

/* cmocka.h defines `fail()` and `skip()` as object-like macros; `std::ios_base`
 * has members with those names, so every C++ standard header must be parsed
 * before cmocka.h is included. */
#include <cmocka.h>

static void test_option_value(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser.add_option('n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                      "name");

    const char *argv[] = {"cpp_test", "--name", "alice"};
    auto result = parser.parse(3, argv);
    assert_false(result.has_error());

    auto name = result.get_string("name");
    assert_true(name.has_value());
    assert_string_equal("alice", name->c_str());
}

static void test_missing_value_reports_error(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser.add_option('n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                      "name");

    const char *argv[] = {"cpp_test", "--name"};
    auto result = parser.parse(2, argv);
    assert_true(result.has_error());
    assert_false(result.error().empty());
}

static void test_positional(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser.add_positional(OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                          "input");

    const char *argv[] = {"cpp_test", "file.txt"};
    auto result = parser.parse(2, argv);
    assert_false(result.has_error());

    auto input = result.get_string("input");
    assert_true(input.has_value());
    assert_string_equal("file.txt", input->c_str());
}

static void test_flag_and_move(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    auto flag = parser.add_option('v', "verbose", OPTIX_NARGS_0,
                                  OPTIX_TYPE_NONE, "Verbose", "verbose");
    flag.action(OPTIX_STORE_TRUE);
    optix_c::Parser moved(std::move(parser));

    const char *argv[] = {"cpp_test", "-v"};
    auto result = moved.parse(2, argv);
    assert_false(result.has_error());

    auto verbose = result.get_bool("verbose");
    assert_true(verbose.has_value());
    assert_true(*verbose);
}

static void test_string_vector_overload(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser.add_option('n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                      "name");

    std::vector<std::string> args = {"cpp_test", "--name", "bob"};
    auto result = parser.parse(args);
    assert_false(result.has_error());

    auto name = result.get_string("name");
    assert_true(name.has_value());
    assert_string_equal("bob", name->c_str());
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_option_value),
        cmocka_unit_test(test_missing_value_reports_error),
        cmocka_unit_test(test_positional),
        cmocka_unit_test(test_flag_and_move),
        cmocka_unit_test(test_string_vector_overload),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
