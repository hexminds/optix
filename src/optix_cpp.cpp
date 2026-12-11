/**
 * @file optix_cpp.cpp
 * @brief Implementation of the optix C++ wrapper.
 */

#include "optix/optix.hpp"

#include "optix_internal.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <vector>

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace {

using ValidatorFn = std::function<bool(const std::string &, std::string &)>;

struct ValidatorState {
    std::unordered_map<struct optix_option *, ValidatorFn> validators;
};

ValidatorState *get_cpp_state(struct optix *parser) {
    return parser ? static_cast<ValidatorState *>(parser->cpp_state) : nullptr;
}

void free_cpp_state(struct optix *parser) {
    if (parser && parser->cpp_state) {
        delete static_cast<ValidatorState *>(parser->cpp_state);
        parser->cpp_state = nullptr;
    }
}

bool validator_bridge(const char *value, char *error_buf,
                      size_t error_buf_size) {
    struct optix_option *opt = optix_get_validator_context();
    if (!opt || !opt->owner) {
        return true;
    }

    ValidatorState *state = get_cpp_state(opt->owner);
    if (!state) {
        return true;
    }

    auto it = state->validators.find(opt);
    if (it == state->validators.end()) {
        return true;
    }

    std::string err;
    bool ok = it->second(value ? value : "", err);
    if (!ok && error_buf && error_buf_size > 0) {
        std::snprintf(error_buf, error_buf_size, "%s", err.c_str());
    }
    return ok;
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// ParseError
// ---------------------------------------------------------------------------

namespace optix_c {

ParseError::ParseError(const std::string &message, int error_code)
    : std::runtime_error(message), error_code_(error_code) {}

int ParseError::error_code() const noexcept { return error_code_; }

// ---------------------------------------------------------------------------
// Option
// ---------------------------------------------------------------------------

Option::Option(struct optix_option *handle) : handle_(handle) {}

Option &Option::default_value(std::string_view value) {
    optix_option_set_default(handle_, std::string(value).c_str());
    return *this;
}

Option &Option::required(bool req) {
    optix_option_set_required(handle_, req);
    return *this;
}

Option &Option::metavar(std::string_view name) {
    optix_option_set_metavar(handle_, std::string(name).c_str());
    return *this;
}

Option &Option::action(optix_action act) {
    optix_option_set_action(handle_, act);
    return *this;
}

Option &Option::choices(std::vector<std::string> choice_list) {
    std::vector<const char *> c_strs;
    c_strs.reserve(choice_list.size());
    for (const auto &s : choice_list) {
        c_strs.push_back(s.c_str());
    }
    optix_option_set_choices(handle_, c_strs.data(), c_strs.size());
    return *this;
}

Option &
Option::validator(std::function<bool(const std::string &, std::string &)> fn) {
    if (handle_ && handle_->owner) {
        ValidatorState *state = get_cpp_state(handle_->owner);
        if (state) {
            state->validators[handle_] = std::move(fn);
            optix_option_set_validator(handle_, validator_bridge);
        }
    }
    return *this;
}

struct optix_option *Option::handle() const noexcept { return handle_; }

// ---------------------------------------------------------------------------
// Group
// ---------------------------------------------------------------------------

Group::Group(struct optix_group *handle) : handle_(handle) {}

Option Group::add_option(char short_name, std::string_view long_name,
                         optix_nargs nargs, optix_type type,
                         std::string_view help, std::string_view dest) {
    struct optix *owner = handle_ ? handle_->owner : nullptr;
    auto *opt = optix_add_option(
        owner, short_name, std::string(long_name).c_str(), nargs, type,
        std::string(help).c_str(), std::string(dest).c_str());
    if (opt) {
        optix_group_add_option(handle_, opt);
    }
    return Option(opt);
}

Option Group::add_positional(optix_nargs nargs, optix_type type,
                             std::string_view help, std::string_view dest) {
    struct optix *owner = handle_ ? handle_->owner : nullptr;
    auto *opt =
        optix_add_positional(owner, nargs, type, std::string(help).c_str(),
                             std::string(dest).c_str());
    if (opt) {
        optix_group_add_option(handle_, opt);
    }
    return Option(opt);
}

struct optix_group *Group::handle() const noexcept { return handle_; }

// ---------------------------------------------------------------------------
// Mutex
// ---------------------------------------------------------------------------

Mutex::Mutex(struct optix_mutex *handle) : handle_(handle) {}

void Mutex::add_option(Option &option) {
    optix_mutex_add_option(handle_, option.handle());
}

struct optix_mutex *Mutex::handle() const noexcept { return handle_; }

// ---------------------------------------------------------------------------
// Result
// ---------------------------------------------------------------------------

Result::Result(struct optix_result *handle) : handle_(handle) {}

Result::~Result() {
    if (handle_) {
        optix_result_free(handle_);
        handle_ = nullptr;
    }
}

Result::Result(Result &&other) noexcept : handle_(other.handle_) {
    other.handle_ = nullptr;
}

Result &Result::operator=(Result &&other) noexcept {
    if (this != &other) {
        if (handle_) {
            optix_result_free(handle_);
        }
        handle_ = other.handle_;
        other.handle_ = nullptr;
    }
    return *this;
}

std::optional<std::string> Result::get_string(std::string_view dest) const {
    const char *val = optix_get_string(handle_, std::string(dest).c_str());
    if (val) {
        return std::string(val);
    }
    return std::nullopt;
}

std::optional<int> Result::get_int(std::string_view dest) const {
    const char *val = optix_get_string(handle_, std::string(dest).c_str());
    if (!val) {
        return std::nullopt;
    }
    return optix_get_int(handle_, std::string(dest).c_str());
}

std::optional<unsigned int> Result::get_uint(std::string_view dest) const {
    const char *val = optix_get_string(handle_, std::string(dest).c_str());
    if (!val) {
        return std::nullopt;
    }
    return optix_get_uint(handle_, std::string(dest).c_str());
}

std::optional<float> Result::get_float(std::string_view dest) const {
    const char *val = optix_get_string(handle_, std::string(dest).c_str());
    if (!val) {
        return std::nullopt;
    }
    return optix_get_float(handle_, std::string(dest).c_str());
}

std::optional<double> Result::get_double(std::string_view dest) const {
    const char *val = optix_get_string(handle_, std::string(dest).c_str());
    if (!val) {
        return std::nullopt;
    }
    return optix_get_double(handle_, std::string(dest).c_str());
}

std::optional<bool> Result::get_bool(std::string_view dest) const {
    const char *val = optix_get_string(handle_, std::string(dest).c_str());
    if (!val) {
        return std::nullopt;
    }
    return optix_get_bool(handle_, std::string(dest).c_str());
}

bool Result::has_error() const noexcept {
    if (!handle_)
        return false;
    return optix_result_error_code(handle_) != OPTIX_OK;
}

std::string Result::error() const {
    if (!handle_) {
        return "";
    }
    const char *msg = optix_result_error(handle_);
    return msg ? std::string(msg) : "";
}

int Result::error_code() const noexcept {
    if (!handle_) {
        return OPTIX_OK;
    }
    return (int)optix_result_error_code(handle_);
}

struct optix_result *Result::handle() const noexcept { return handle_; }

// ---------------------------------------------------------------------------
// Parser
// ---------------------------------------------------------------------------

Parser::Parser(std::string_view prog, std::string_view description)
    : handle_(optix_new(std::string(prog).c_str(),
                        std::string(description).c_str())) {
    if (handle_) {
        handle_->cpp_state = new ValidatorState();
    }
}

Parser::~Parser() {
    if (handle_) {
        free_cpp_state(handle_);
        optix_free(handle_);
        handle_ = nullptr;
    }
}

Parser::Parser(Parser &&other) noexcept : handle_(other.handle_) {
    other.handle_ = nullptr;
}

Parser &Parser::operator=(Parser &&other) noexcept {
    if (this != &other) {
        if (handle_) {
            free_cpp_state(handle_);
            optix_free(handle_);
        }
        handle_ = other.handle_;
        other.handle_ = nullptr;
    }
    return *this;
}

Parser &Parser::set_prog(std::string_view prog) {
    optix_set_prog(handle_, std::string(prog).c_str());
    return *this;
}

Parser &Parser::set_description(std::string_view description) {
    optix_set_description(handle_, std::string(description).c_str());
    return *this;
}

Parser &Parser::set_epilog(std::string_view epilog) {
    optix_set_epilog(handle_, std::string(epilog).c_str());
    return *this;
}

Parser &Parser::set_usage(std::string_view usage) {
    optix_set_usage(handle_, std::string(usage).c_str());
    return *this;
}

Option Parser::add_option(char short_name, std::string_view long_name,
                          optix_nargs nargs, optix_type type,
                          std::string_view help, std::string_view dest) {
    auto *opt = optix_add_option(
        handle_, short_name, std::string(long_name).c_str(), nargs, type,
        std::string(help).c_str(), std::string(dest).c_str());
    return Option(opt);
}

Option Parser::add_option(std::string_view long_name, optix_nargs nargs,
                          optix_type type, std::string_view help,
                          std::string_view dest) {
    auto *opt = optix_add_option(handle_, '\0', std::string(long_name).c_str(),
                                 nargs, type, std::string(help).c_str(),
                                 std::string(dest).c_str());
    return Option(opt);
}

Option Parser::add_positional(optix_nargs nargs, optix_type type,
                              std::string_view help, std::string_view dest) {
    auto *opt =
        optix_add_positional(handle_, nargs, type, std::string(help).c_str(),
                             std::string(dest).c_str());
    return Option(opt);
}

Group Parser::add_group(std::string_view title, std::string_view description) {
    auto *grp = optix_add_group(handle_, std::string(title).c_str(),
                                std::string(description).c_str());
    return Group(grp);
}

Mutex Parser::add_mutex(Group *group) {
    struct optix_group *grp = group ? group->handle() : nullptr;
    auto *mtx = optix_add_mutex(handle_, grp);
    return Mutex(mtx);
}

Result Parser::parse(int argc, const char **argv) {
    auto *result = optix_parse(handle_, argc, argv);
    return Result(result);
}

Result Parser::parse(const std::vector<std::string> &args) {
    std::vector<const char *> c_args;
    c_args.reserve(args.size());
    for (const auto &a : args) {
        c_args.push_back(a.c_str());
    }
    auto *result =
        optix_parse(handle_, static_cast<int>(c_args.size()), c_args.data());
    return Result(result);
}

void Parser::print_help() const { optix_print_help(handle_); }

void Parser::print_usage() const { optix_print_usage(handle_); }

void Parser::print_version() const { optix_print_version(handle_); }

struct optix *Parser::handle() const noexcept { return handle_; }

} // namespace optix_c
