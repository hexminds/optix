#pragma once

#ifdef __cplusplus

#include "optix_export.h"

/**
 * @file optix.hpp
 * @brief Modern C++ wrapper for the optix command-line parsing library.
 *
 * Provides RAII-based classes, method chaining, std::optional value access,
 * and exception-based error handling over the underlying C implementation.
 */

#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

extern "C" {
#include "optix_argument.h"
#include "optix_command.h"
#include "optix_config.h"
#include "optix_error.h"
#include "optix_format.h"
#include "optix_group.h"
#include "optix_memory.h"
#include "optix_mutex.h"
#include "optix_namespace.h"
#include "optix_types.h"
#include "optix_validator.h"
}

namespace optix_c {

/**
 * @brief Exception thrown when argument parsing fails.
 *
 * Wraps the C error code and provides a human-readable message.
 */
class ParseError : public std::runtime_error {
public:
    /**
     * @brief Construct a ParseError.
     * @param message Human-readable error description.
     * @param error_code Numeric error code from the C library.
     */
    explicit OPTIX_API ParseError(const std::string &message,
                                  int error_code = 0);

    /**
     * @brief Get the numeric error code.
     * @return The C library error code.
     */
    OPTIX_API int error_code() const noexcept;

private:
    int error_code_;
};

/**
 * @brief RAII wrapper around a C optix_option handle.
 *
 * Supports fluent method chaining for configuring option properties.
 * Does not own the underlying handle; lifetime is managed by the Parser.
 */
class Option {
public:
    /**
     * @brief Construct from a C option handle.
     * @param handle Pointer to the C optix_option. Must not be NULL.
     */
    explicit OPTIX_API Option(struct optix_option *handle);

    /**
     * @brief Set the default value for this option.
     * @param value Default value as a string.
     * @return Reference to this Option for chaining.
     */
    OPTIX_API Option &default_value(std::string_view value);

    /**
     * @brief Set whether this option is required.
     * @param req True to require the option, false to make it optional.
     * @return Reference to this Option for chaining.
     */
    OPTIX_API Option &required(bool req);

    /**
     * @brief Set the metavar for help text.
     * @param name Metavar name shown in usage/help output.
     * @return Reference to this Option for chaining.
     */
    OPTIX_API Option &metavar(std::string_view name);

    /**
     * @brief Set the action performed when this option is encountered.
     * @param act The action to perform.
     * @return Reference to this Option for chaining.
     */
    OPTIX_API Option &action(optix_action act);

    /**
     * @brief Set the allowed choices for this option.
     * @param choice_list Vector of allowed string values.
     * @return Reference to this Option for chaining.
     */
    OPTIX_API Option &choices(std::vector<std::string> choice_list);

    /**
     * @brief Set a custom validator for this option's value.
     *
     * The validator function receives the parsed value and an error string
     * to populate if validation fails.
     *
     * The function is copied into the owning parser and lives until that
     * parser is destroyed, so it must be installed before the parser is
     * frozen; installing it on a frozen parser is a no-op, matching the C
     * API.
     *
     * @param fn Validator function: returns true if valid, false otherwise.
     *            On failure, writes the reason into the second parameter.
     * @return Reference to this Option for chaining.
     */
    OPTIX_API Option &
    validator(std::function<bool(const std::string &, std::string &)> fn);

    /**
     * @brief Get the underlying C handle.
     * @return Pointer to the C optix_option.
     */
    OPTIX_API struct optix_option *handle() const noexcept;

private:
    struct optix_option *handle_;
};

/**
 * @brief RAII wrapper around a C optix_group handle.
 *
 * Represents a named group of options displayed together in help output.
 */
class Group {
public:
    /**
     * @brief Construct from a C group handle.
     * @param handle Pointer to the C optix_group. Must not be NULL.
     */
    explicit OPTIX_API Group(struct optix_group *handle);

    /**
     * @brief Add an option to this group.
     * @param short_name Single-character short option name (e.g., 'v'), or '\0'
     * for none.
     * @param long_name Long option name (e.g., "verbose").
     * @param nargs Number of arguments the option accepts.
     * @param type Type of the parsed value.
     * @param help Help text for this option.
     * @param dest Destination variable name for storing the parsed value.
     * @return Option wrapper for further configuration via method chaining.
     */
    OPTIX_API Option add_option(char short_name, std::string_view long_name,
                                optix_nargs nargs, optix_type type,
                                std::string_view help, std::string_view dest);

    /**
     * @brief Add a positional argument to this group.
     * @param nargs Number of arguments this positional accepts.
     * @param type Type of the parsed value.
     * @param help Help text for this positional argument.
     * @param dest Destination variable name for storing the parsed value.
     * @return Option wrapper for further configuration via method chaining.
     */
    OPTIX_API Option add_positional(optix_nargs nargs, optix_type type,
                                    std::string_view help,
                                    std::string_view dest);

    /**
     * @brief Get the underlying C handle.
     * @return Pointer to the C optix_group.
     */
    OPTIX_API struct optix_group *handle() const noexcept;

private:
    struct optix_group *handle_;
};

/**
 * @brief RAII wrapper around a C optix_mutex handle.
 *
 * Represents a mutually exclusive group of options.
 */
class Mutex {
public:
    /**
     * @brief Construct from a C mutex handle.
     * @param handle Pointer to the C optix_mutex. Must not be NULL.
     */
    explicit OPTIX_API Mutex(struct optix_mutex *handle);

    /**
     * @brief Add an option to this mutually exclusive group.
     * @param option Reference to the Option to add.
     */
    OPTIX_API void add_option(Option &option);

    /**
     * @brief Get the underlying C handle.
     * @return Pointer to the C optix_mutex.
     */
    OPTIX_API struct optix_mutex *handle() const noexcept;

private:
    struct optix_mutex *handle_;
};

/**
 * @brief RAII wrapper around a C optix_result handle.
 *
 * Owns the result handle and frees it on destruction.
 * Provides type-safe accessors that return std::optional.
 * Non-copyable, movable.
 */
class Result {
public:
    /**
     * @brief Construct from a C result handle, taking ownership.
     * @param handle Pointer to the C optix_result. May be NULL.
     */
    explicit OPTIX_API Result(struct optix_result *handle);

    /**
     * @brief Destructor. Frees the underlying C result.
     */
    OPTIX_API ~Result();

    /** @brief Copy is prohibited. */
    Result(const Result &) = delete;
    /** @brief Copy assignment is prohibited. */
    Result &operator=(const Result &) = delete;

    /**
     * @brief Move constructor.
     * @param other Result to move from. Left in a valid empty state.
     */
    OPTIX_API Result(Result &&other) noexcept;

    /**
     * @brief Move assignment operator.
     * @param other Result to move from. Left in a valid empty state.
     * @return Reference to this.
     */
    OPTIX_API Result &operator=(Result &&other) noexcept;

    /**
     * @brief Get a string value from the result.
     * @param dest Destination variable name.
     * @return The value if present, std::nullopt otherwise.
     */
    OPTIX_API std::optional<std::string>
    get_string(std::string_view dest) const;

    /**
     * @brief Get a signed integer value from the result.
     * @param dest Destination variable name.
     * @return The value if present, std::nullopt otherwise.
     */
    OPTIX_API std::optional<int> get_int(std::string_view dest) const;

    /**
     * @brief Get an unsigned integer value from the result.
     * @param dest Destination variable name.
     * @return The value if present, std::nullopt otherwise.
     */
    OPTIX_API std::optional<unsigned int> get_uint(std::string_view dest) const;

    /**
     * @brief Get a float value from the result.
     * @param dest Destination variable name.
     * @return The value if present, std::nullopt otherwise.
     */
    OPTIX_API std::optional<float> get_float(std::string_view dest) const;

    /**
     * @brief Get a double value from the result.
     * @param dest Destination variable name.
     * @return The value if present, std::nullopt otherwise.
     */
    OPTIX_API std::optional<double> get_double(std::string_view dest) const;

    /**
     * @brief Get a boolean value from the result.
     * @param dest Destination variable name.
     * @return The value if present, std::nullopt otherwise.
     */
    OPTIX_API std::optional<bool> get_bool(std::string_view dest) const;

    /**
     * @brief Check whether the parse result contains an error.
     * @return True if an error occurred during parsing.
     */
    OPTIX_API bool has_error() const noexcept;

    /**
     * @brief Get the error message string.
     * @return The error message, or an empty string if no error.
     */
    OPTIX_API std::string error() const;

    /**
     * @brief Get the numeric error code.
     * @return The C error code, or OPTIX_OK if no error.
     */
    OPTIX_API int error_code() const noexcept;

    /**
     * @brief Get the underlying C handle.
     * @return Pointer to the C optix_result.
     */
    OPTIX_API struct optix_result *handle() const noexcept;

private:
    struct optix_result *handle_;
};

/**
 * @brief Main argument parser class.
 *
 * Owns the underlying C parser handle and provides a modern C++ API
 * for configuring options, groups, mutexes, and parsing command-line arguments.
 * Supports method chaining for configuration and RAII for resource management.
 * Non-copyable, movable.
 */
class Parser {
public:
    /**
     * @brief Construct a new parser.
     * @param prog Program name (shown in usage/help). Empty for auto-detect.
     * @param description Program description shown in help output.
     */
    explicit OPTIX_API Parser(std::string_view prog = "",
                              std::string_view description = "");

    /**
     * @brief Destructor. Frees the underlying C parser and all owned resources.
     */
    OPTIX_API ~Parser();

    /** @brief Copy is prohibited. */
    Parser(const Parser &) = delete;
    /** @brief Copy assignment is prohibited. */
    Parser &operator=(const Parser &) = delete;

    /**
     * @brief Move constructor.
     * @param other Parser to move from. Left in a valid empty state.
     */
    OPTIX_API Parser(Parser &&other) noexcept;

    /**
     * @brief Move assignment operator.
     * @param other Parser to move from. Left in a valid empty state.
     * @return Reference to this.
     */
    OPTIX_API Parser &operator=(Parser &&other) noexcept;

    /**
     * @brief Set the program name.
     * @param prog Program name string.
     * @return Reference to this Parser for chaining.
     */
    OPTIX_API Parser &set_prog(std::string_view prog);

    /**
     * @brief Set the program description.
     * @param description Description shown in help output.
     * @return Reference to this Parser for chaining.
     */
    OPTIX_API Parser &set_description(std::string_view description);

    /**
     * @brief Set the epilog text shown after options in help output.
     * @param epilog Epilog text.
     * @return Reference to this Parser for chaining.
     */
    OPTIX_API Parser &set_epilog(std::string_view epilog);

    /**
     * @brief Set a custom usage string.
     * @param usage Custom usage line (overrides auto-generated usage).
     * @return Reference to this Parser for chaining.
     */
    OPTIX_API Parser &set_usage(std::string_view usage);

    /**
     * @brief Add an option with both short and long names.
     * @param short_name Single-character short option name, or '\0' for none.
     * @param long_name Long option name (e.g., "output").
     * @param nargs Number of arguments the option accepts.
     * @param type Type of the parsed value.
     * @param help Help text for this option.
     * @param dest Destination variable name for storing the parsed value.
     * @return Option wrapper for further configuration.
     */
    OPTIX_API Option add_option(char short_name, std::string_view long_name,
                                optix_nargs nargs = OPTIX_NARGS_1,
                                optix_type type = OPTIX_TYPE_STRING,
                                std::string_view help = "",
                                std::string_view dest = "");

    /**
     * @brief Add an option with only a long name.
     * @param long_name Long option name (e.g., "output").
     * @param nargs Number of arguments the option accepts.
     * @param type Type of the parsed value.
     * @param help Help text for this option.
     * @param dest Destination variable name for storing the parsed value.
     * @return Option wrapper for further configuration.
     */
    OPTIX_API Option add_option(std::string_view long_name,
                                optix_nargs nargs = OPTIX_NARGS_1,
                                optix_type type = OPTIX_TYPE_STRING,
                                std::string_view help = "",
                                std::string_view dest = "");

    /**
     * @brief Add a positional argument.
     * @param nargs Number of arguments this positional accepts.
     * @param type Type of the parsed value.
     * @param help Help text for this positional argument.
     * @param dest Destination variable name for storing the parsed value.
     * @return Option wrapper for further configuration.
     */
    OPTIX_API Option add_positional(optix_nargs nargs = OPTIX_NARGS_1,
                                    optix_type type = OPTIX_TYPE_STRING,
                                    std::string_view help = "",
                                    std::string_view dest = "");

    /**
     * @brief Add an option group for organized help output.
     * @param title Group title shown in help.
     * @param description Optional group description.
     * @return Group wrapper for adding options to the group.
     */
    OPTIX_API Group add_group(std::string_view title,
                              std::string_view description = "");

    /**
     * @brief Add a mutually exclusive option group.
     * @param group Optional parent group. If non-null, the mutex is added to
     * this group.
     * @return Mutex wrapper for adding options.
     */
    OPTIX_API Mutex add_mutex(Group *group = nullptr);

    /**
     * @brief Parse command-line arguments from argc/argv.
     * @param argc Argument count.
     * @param argv Argument vector.
     * @return Parse result. Check has_error() before accessing values.
     */
    OPTIX_API Result parse(int argc, const char **argv);

    /**
     * @brief Parse command-line arguments from a string vector.
     * @param args Vector of argument strings.
     * @return Parse result. Check has_error() before accessing values.
     */
    OPTIX_API Result parse(const std::vector<std::string> &args);

    /**
     * @brief Print help text to stdout.
     */
    OPTIX_API void print_help() const;

    /**
     * @brief Print usage text to stdout.
     */
    OPTIX_API void print_usage() const;

    /**
     * @brief Print version text to stdout.
     */
    OPTIX_API void print_version() const;

    /**
     * @brief Get the underlying C handle.
     * @return Pointer to the C optix parser.
     */
    OPTIX_API struct optix *handle() const noexcept;

private:
    struct optix *handle_;
};

} // namespace optix_c

#endif // __cplusplus
