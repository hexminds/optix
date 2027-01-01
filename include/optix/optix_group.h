// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/**
 * @file optix_group.h
 * @brief Argument grouping for organized help output.
 *
 * Allows grouping related options together in help output with a
 * title and optional description.
 */

#ifndef OPTIX_GROUP_H
#define OPTIX_GROUP_H

#include "optix_export.h"

#include "optix_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Create a new argument group.
 *
 * Groups provide logical organization in help output. Options assigned
 * to a group are displayed together under the group's title.
 *
 * @param[in,out] parser      The parser to add the group to. Must not be NULL.
 * @param[in] title           The group title shown in help output. Must not
 *                            be NULL.
 * @param[in] description     Optional description shown below the title.
 *                            May be NULL.
 *
 * @return Pointer to the new group, or NULL on allocation failure.
 *
 * @note The group is owned by the parser and freed with optix_free().
 * @note The returned pointer is valid for the lifetime of the parser.
 * @thread_safety Not thread-safe. The parser must not be accessed by
 *                other threads during this call.
 */
OPTIX_API struct optix_group *optix_add_group(struct optix *parser,
                                              const char *title,
                                              const char *description);

/**
 * @brief Add an option to a group.
 *
 * Associates an option with a group so it appears under that group's
 * heading in help output.
 *
 * @param[in,out] group  The group to add the option to. Must not be NULL.
 * @param[in,out] option The option to add. Must not be NULL.
 *
 * @note The option must have been created with optix_add_option() or
 *       optix_add_positional().
 * @thread_safety Not thread-safe. The parser must not be accessed by
 *                other threads during this call.
 */
OPTIX_API void optix_group_add_option(struct optix_group *group,
                                      struct optix_option *option);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_GROUP_H */
