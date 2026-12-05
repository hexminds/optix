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

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_COMPLETE_H */
