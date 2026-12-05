/**
 * @file optix_complete.h
 * @brief Shell completion support.
 *
 * Provides functions to generate shell completion scripts for various
 * shells (bash, zsh, fish, PowerShell). These can be sourced by the
 * user's shell configuration to enable tab-completion for programs
 * using optix.
 */

#ifndef OPTIX_COMPLETE_H
#define OPTIX_COMPLETE_H

#include "optix_export.h"

#include "optix_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Generate bash completion script to stdout.
 *
 * Outputs a complete bash completion function that can be sourced
 * in .bashrc or similar. The script introspects the parser's options
 * and subcommands to provide accurate completions.
 *
 * @param[in] parser The parser to generate completions for. Must not be NULL.
 * @param[in] argc   Reserved for runtime completion context; ignored here.
 * @param[in] argv   Reserved for runtime completion context; ignored here.
 *
 * @note Output is written to stdout.
 * @thread_safety Not thread-safe. The parser must not be accessed by
 *                other threads during this call.
 */
OPTIX_API void optix_complete_bash(struct optix *parser, int argc,
                                   const char **argv);

/**
 * @brief Generate zsh completion script to stdout.
 *
 * Outputs a complete zsh completion function with descriptions for each
 * option, plus the parser's subcommand names.
 *
 * @param[in] parser The parser to generate completions for. Must not be NULL.
 * @param[in] argc   Reserved for runtime completion context; ignored here.
 * @param[in] argv   Reserved for runtime completion context; ignored here.
 *
 * @note Output is written to stdout.
 * @thread_safety Not thread-safe. The parser must not be accessed by
 *                other threads during this call.
 */
OPTIX_API void optix_complete_zsh(struct optix *parser, int argc,
                                  const char **argv);

/**
 * @brief Generate fish completion script to stdout.
 *
 * Outputs complete fish completion rules for the parser's options and
 * subcommand names.
 *
 * @param[in] parser The parser to generate completions for. Must not be NULL.
 * @param[in] argc   Reserved for runtime completion context; ignored here.
 * @param[in] argv   Reserved for runtime completion context; ignored here.
 *
 * @note Output is written to stdout.
 * @thread_safety Not thread-safe. The parser must not be accessed by
 *                other threads during this call.
 */
OPTIX_API void optix_complete_fish(struct optix *parser, int argc,
                                   const char **argv);

/**
 * @brief Generate PowerShell completion script to stdout.
 *
 * Outputs a complete PowerShell tab-completion function for
 * PowerShell 7+ (the `-Native` argument completer).
 *
 * @param[in] parser The parser to generate completions for. Must not be NULL.
 * @param[in] argc   Reserved for runtime completion context; ignored here.
 * @param[in] argv   Reserved for runtime completion context; ignored here.
 *
 * @note Output is written to stdout.
 * @thread_safety Not thread-safe. The parser must not be accessed by
 *                other threads during this call.
 */
OPTIX_API void optix_complete_powershell(struct optix *parser, int argc,
                                         const char **argv);

/**
 * @brief Collect full long-option names that begin with a prefix.
 *
 * Only complete `--name` spellings are returned; short options and subcommands
 * are excluded, matching the rule that abbreviations are never applied during
 * parsing. A NULL or empty prefix selects every long option.
 *
 * @param[in] parser   The parser to inspect. Must not be NULL.
 * @param[in] prefix   Optional prefix, with or without the leading `--`.
 * @param[out] out     Caller array receiving at most @p capacity pointers.
 * @param[in] capacity Number of elements in @p out.
 * @return Number of pointers written to @p out.
 *
 * @note Returned pointers refer to internal static storage and stay valid
 *       until the next call to this function; copy them for longer retention.
 * @thread_safety Not thread-safe because of the shared static storage.
 */
OPTIX_API size_t optix_complete_matches(const struct optix *parser,
                                        const char *prefix, const char **out,
                                        size_t capacity);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_COMPLETE_H */
