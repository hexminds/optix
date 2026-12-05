---
title: "Groups"
description: "Organizing options into logical groups for help output."
---

# Groups

Organizing options into logical groups for help output.

## Complete Example

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("server", "HTTP server");

    /* General options (default group) */
    optix_add_option(parser, 'h', "help", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Show help", NULL);

    /* Network options */
    struct optix_group *network = optix_add_group(parser,
        "Network Options", "Configure network settings");

    struct optix_option *host_opt = optix_add_option(parser,
        'H', "host", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Bind address", "host");
    optix_group_add_option(network, host_opt);

    struct optix_option *port_opt = optix_add_option(parser,
        'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
        "Listen port", "port");
    optix_group_add_option(network, port_opt);

    /* Security options */
    struct optix_group *security = optix_add_group(parser,
        "Security Options", "Configure security settings");

    struct optix_option *ssl_opt = optix_add_option(parser,
        's', "ssl", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Enable SSL/TLS", "ssl");
    optix_group_add_option(security, ssl_opt);

    struct optix_option *cert_opt = optix_add_option(parser,
        'c', "cert", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "SSL certificate file", "cert");
    optix_group_add_option(security, cert_opt);

    struct optix_option *key_opt = optix_add_option(parser,
        'k', "key", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "SSL key file", "key");
    optix_group_add_option(security, key_opt);

    /* Logging options */
    struct optix_group *logging = optix_add_group(parser,
        "Logging Options", "Configure logging");

    struct optix_option *log_level_opt = optix_add_option(parser,
        'l', "log-level", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Log level (debug, info, warn, error)", "log_level");
    optix_group_add_option(logging, log_level_opt);

    struct optix_option *log_file_opt = optix_add_option(parser,
        'f', "log-file", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Log output file", "log_file");
    optix_group_add_option(logging, log_file_opt);

    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("Host: %s\n", optix_get_string(result, "host"));
    printf("Port: %d\n", optix_get_int(result, "port"));
    printf("SSL: %s\n", optix_get_bool(result, "ssl") ? "enabled" : "disabled");
    printf("Log level: %s\n", optix_get_string(result, "log_level"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Help Output

```
usage: server [-h] [-H HOST] [-p PORT] [-s] [-c CERT] [-k KEY]
              [-l LOG_LEVEL] [-f LOG_FILE]

HTTP server

Network Options:
  Configure network settings
  -H, --host HOST          Bind address
  -p, --port PORT          Listen port

Security Options:
  Configure security settings
  -s, --ssl                Enable SSL/TLS
  -c, --cert CERT          SSL certificate file
  -k, --key KEY            SSL key file

Logging Options:
  Configure logging
  -l, --log-level LEVEL    Log level (debug, info, warn, error)
  -f, --log-file FILE      Log output file

options:
  -h, --help               Show this help message and exit
```

## Key Points

- Groups organize options in help output
- Options not in any group appear in the default "options" section
- Groups are displayed in creation order
- Useful for complex CLIs with many options
