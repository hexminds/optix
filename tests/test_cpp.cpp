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

static void test_option_default_and_long_only(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser
        .add_option('n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Name",
                    "name")
        .default_value("guest")
        .metavar("NAME");
    parser
        .add_option("verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Verbose",
                    "verbose")
        .action(OPTIX_STORE_TRUE);

    const char *argv[] = {"cpp_test"};
    auto result = parser.parse(1, argv);
    assert_false(result.has_error());

    auto name = result.get_string("name");
    assert_true(name.has_value());
    assert_string_equal("guest", name->c_str());

    auto verbose = result.get_bool("verbose");
    assert_false(verbose.has_value());
}

static void test_required_and_choices(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    std::vector<std::string> choices = {"fast", "slow"};
    parser
        .add_option('m', "mode", OPTIX_NARGS_1, OPTIX_TYPE_ENUM, "Mode", "mode")
        .choices(choices)
        .required(true);

    const char *missing[] = {"cpp_test"};
    auto missing_result = parser.parse(1, missing);
    assert_true(missing_result.has_error());
    assert_int_equal(OPTIX_ERROR_MISSING_ARGUMENT, missing_result.error_code());

    const char *bad[] = {"cpp_test", "--mode", "turbo"};
    auto bad_result = parser.parse(3, bad);
    assert_true(bad_result.has_error());
    assert_int_equal(OPTIX_ERROR_INVALID_VALUE, bad_result.error_code());

    const char *good[] = {"cpp_test", "--mode", "fast"};
    auto good_result = parser.parse(3, good);
    assert_false(good_result.has_error());
    auto mode = good_result.get_string("mode");
    assert_true(mode.has_value());
    assert_string_equal("fast", mode->c_str());
}

static void test_typed_getters(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser.add_option('i', "int", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Int", "ival");
    parser.add_option('u', "uint", OPTIX_NARGS_1, OPTIX_TYPE_UINT, "Uint",
                      "uval");
    parser.add_option('f', "float", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Float",
                      "fval");
    parser.add_option('d', "double", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE, "Double",
                      "dval");
    parser
        .add_option('v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE, "Verbose",
                    "flag")
        .action(OPTIX_STORE_TRUE);

    const char *argv[] = {"cpp_test", "-i",  "0",  "-u",  "7",
                          "-f",       "1.5", "-d", "2.5", "-v"};
    auto result = parser.parse(10, argv);
    assert_false(result.has_error());

    auto ival = result.get_int("ival");
    assert_true(ival.has_value());
    assert_int_equal(0, *ival);

    auto uval = result.get_uint("uval");
    assert_true(uval.has_value());
    assert_int_equal(7, *uval);

    auto fval = result.get_float("fval");
    assert_true(fval.has_value());
    assert_true(*fval == 1.5f);

    auto dval = result.get_double("dval");
    assert_true(dval.has_value());
    assert_true(*dval == 2.5);

    auto flag = result.get_bool("flag");
    assert_true(flag.has_value());
    assert_true(*flag);

    assert_false(result.get_int("missing").has_value());
    assert_false(result.get_string("missing").has_value());
}

static void test_group_and_mutex(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    auto group = parser.add_group("Input", "Input options");
    assert_non_null(group.handle());

    auto first = parser.add_option('a', "alpha", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                                   "Alpha", "alpha");
    auto second = parser.add_option('b', "beta", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                                    "Beta", "beta");

    auto mutex = parser.add_mutex();
    assert_non_null(mutex.handle());
    mutex.add_option(first);
    mutex.add_option(second);

    const char *single[] = {"cpp_test", "-a"};
    auto ok = parser.parse(2, single);
    assert_false(ok.has_error());

    const char *both[] = {"cpp_test", "-a", "-b"};
    auto conflict = parser.parse(3, both);
    assert_true(conflict.has_error());
    assert_int_equal(OPTIX_ERROR_CONFLICT, conflict.error_code());
}

static void test_group_add_option(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    auto group = parser.add_group("Extras", "Extra options");
    group.add_option('e', "extra", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Extra",
                     "extra");

    const char *argv[] = {"cpp_test", "--extra", "v"};
    auto result = parser.parse(3, argv);
    assert_false(result.has_error());

    auto extra = result.get_string("extra");
    assert_true(extra.has_value());
    assert_string_equal("v", extra->c_str());
}

static void test_group_add_positional(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    auto group = parser.add_group("Inputs", "Input options");
    group.add_positional(OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");

    const char *argv[] = {"cpp_test", "file.txt"};
    auto result = parser.parse(2, argv);
    assert_false(result.has_error());

    auto input = result.get_string("input");
    assert_true(input.has_value());
    assert_string_equal("file.txt", input->c_str());
}

static void test_validator_accepts(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser
        .add_option('m', "mode", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Mode",
                    "mode")
        .validator([](const std::string &value, std::string &err) {
            (void)err;
            return value == "ok";
        });

    const char *argv[] = {"cpp_test", "--mode", "ok"};
    auto result = parser.parse(3, argv);
    assert_false(result.has_error());

    auto mode = result.get_string("mode");
    assert_true(mode.has_value());
    assert_string_equal("ok", mode->c_str());
}

static void test_validator_rejects(void **state) {
    (void)state;
    optix_c::Parser parser("cpp_test", "C++ wrapper test");
    parser
        .add_option("num", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Number", "num")
        .validator([](const std::string &value, std::string &err) {
            if (value == "bad") {
                err = "value must not be bad";
                return false;
            }
            return true;
        });

    const char *argv[] = {"cpp_test", "--num", "bad"};
    auto result = parser.parse(3, argv);
    assert_true(result.has_error());
    assert_int_equal(OPTIX_ERROR_INVALID_VALUE, result.error_code());
    assert_string_equal("value must not be bad", result.error().c_str());
}

static void test_setters_and_move(void **state) {
    (void)state;
    optix_c::Parser first("first", "desc");
    first.set_prog("renamed")
        .set_description("new desc")
        .set_epilog("epilog")
        .set_usage("renamed [OPTIONS]");

    optix_c::Parser second("second", "desc");
    second = std::move(first);
    assert_null(first.handle());
    assert_non_null(second.handle());

    const char *argv[] = {"renamed"};
    auto result = second.parse(1, argv);
    assert_false(result.has_error());

    optix_c::Result moved(std::move(result));
    assert_false(moved.has_error());

    optix_c::Result assigned(nullptr);
    assigned = std::move(moved);
    assert_false(assigned.has_error());
    assert_non_null(assigned.handle());
}

static void test_parse_error_type(void **state) {
    (void)state;
    optix_c::ParseError error("bad input", OPTIX_ERROR_INVALID_VALUE);
    assert_string_equal("bad input", error.what());
    assert_int_equal(OPTIX_ERROR_INVALID_VALUE, error.error_code());
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_option_value),
        cmocka_unit_test(test_missing_value_reports_error),
        cmocka_unit_test(test_positional),
        cmocka_unit_test(test_flag_and_move),
        cmocka_unit_test(test_string_vector_overload),
        cmocka_unit_test(test_option_default_and_long_only),
        cmocka_unit_test(test_required_and_choices),
        cmocka_unit_test(test_typed_getters),
        cmocka_unit_test(test_group_and_mutex),
        cmocka_unit_test(test_group_add_option),
        cmocka_unit_test(test_group_add_positional),
        cmocka_unit_test(test_validator_accepts),
        cmocka_unit_test(test_validator_rejects),
        cmocka_unit_test(test_setters_and_move),
        cmocka_unit_test(test_parse_error_type),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
