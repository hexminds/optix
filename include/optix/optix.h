/**
 * @file optix.h
 * @brief Convenience header for the optix library.
 *
 * Including this single header provides access to all public API
 * functions, types, and enumerations. This is the recommended way
 * to use the library.
 *
 * @code
 * #include <optix/optix.h>
 * @endcode
 *
 * @see optix_types.h for core types and enumerations
 * @see optix_argument.h for parser creation and option configuration
 * @see optix_namespace.h for parsing and value access
 * @see optix_format.h for help output
 * @see optix_version.h for version information
 */

#ifndef OPTIX_H
#define OPTIX_H

#include "optix_arena.h"
#include "optix_argument.h"
#include "optix_batch.h"
#include "optix_color.h"
#include "optix_command.h"
#include "optix_complete.h"
#include "optix_config.h"
#include "optix_error.h"
#include "optix_format.h"
#include "optix_group.h"
#include "optix_i18n.h"
#include "optix_json.h"
#include "optix_lazy.h"
#include "optix_manpage.h"
#include "optix_memory.h"
#include "optix_mutex.h"
#include "optix_namespace.h"
#include "optix_plugin.h"
#include "optix_thread.h"
#include "optix_types.h"
#include "optix_unicode.h"
#include "optix_validator.h"
#include "optix_validator_extra.h"
#include "optix_version.h"

#endif /* OPTIX_H */
