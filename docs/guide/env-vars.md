---
title: Environment Variables
description: Using environment variables with arguments
---

# Environment Variables

optix can read default values from environment variables.

## Basic Usage

```c
optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Server port", "PORT");

/* Check environment variable as fallback */
int port = optix_get_int(result, "port");
if (port == 0) {
    const char *env_port = getenv("MYAPP_PORT");
    if (env_port) {
        port = atoi(env_port);
    } else {
        port = 8080; /* Default */
    }
}
```

## Environment Variable Pattern

### Define Constants

```c
#define ENV_PREFIX "MYAPP_"
#define ENV_PORT   ENV_PREFIX "PORT"
#define ENV_HOST   ENV_PREFIX "HOST"
#define ENV_VERBOSE ENV_PREFIX "VERBOSE"
```

### Apply Defaults

```c
int apply_env_defaults(struct optix_result *result) {
    /* Port */
    if (optix_get_int(result, "port") == 0) {
        const char *env = getenv(ENV_PORT);
        if (env) {
            /* Set default from environment */
        }
    }

    /* Host */
    if (!optix_get_string(result, "host")) {
        const char *env = getenv(ENV_HOST);
        if (env) {
            /* Set default from environment */
        }
    }

    return 0;
}
```

## Example: Environment-Aware CLI

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

#define APP_ENV_PREFIX "MYTOOL_"

static const char *get_env_or_default(const char *env_name, const char *def) {
    const char *val = getenv(env_name);
    return val ? val : def;
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("mytool", "A configurable tool");

    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Server port", "PORT");
    optix_add_option(parser, 'H', "host", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Server host", "HOST");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return 0;
    }

    /* Apply environment variable defaults */
    int port = optix_get_int(result, "port");
    const char *host = optix_get_string(result, "host");
    int verbose = optix_get_bool(result, "verbose");

    if (port == 0) {
        const char *env_port = getenv(APP_ENV_PREFIX "PORT");
        port = env_port ? atoi(env_port) : 8080;
    }

    if (!host) {
        host = get_env_or_default(APP_ENV_PREFIX "HOST", "localhost");
    }

    if (!verbose) {
        const char *env_verbose = getenv(APP_ENV_PREFIX "VERBOSE");
        verbose = env_verbose && atoi(env_verbose);
    }

    printf("Server: %s:%d\n", host, port);
    printf("Verbose: %s\n", verbose ? "yes" : "no");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Environment Variable Naming

Follow these conventions:

| Convention | Example | Usage |
|------------|---------|-------|
| `APP_OPTION` | `MYAPP_PORT` | Unix/Linux/macOS |
| `APP_OPTION` | `MYAPP_PORT` | Windows (recommended) |

## Best Practices

1. **Document env vars** - List them in help text
2. **Use prefix** - Avoid namespace collisions
3. **CLI overrides env** - Command-line takes precedence
4. **Validate env values** - Same validation as CLI arguments
5. **Provide defaults** - Don't require env vars

## Next Steps

- [Config Files](./config-files) - Loading from config files
- [API: Config](../api/config) - Complete API reference
