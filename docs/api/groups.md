---
title: "Groups API"
description: "Organize options into logical groups for help output."
---

# Groups API

Organizing options into logical groups for help output.

## Functions

### `optix_add_group`

```c
struct optix_group *optix_add_group(struct optix *parser,
                                          const char *title,
                                          const char *description);
```

Create a new argument group.

**Parameters:**
- `title` — Group title shown in help output
- `description` — Optional description below the title

**Returns:** Group pointer, or NULL on failure.

### `optix_group_add_option`

```c
void optix_group_add_option(struct optix_group *group,
                               struct optix_option *option);
```

Add an option to a group.

## Example

```c
struct optix *parser = optix_new("myapp", "Application");

/* Create a group */
struct optix_group *network = optix_add_group(parser,
    "Network Options", "Configure network settings");

/* Add options to the group */
struct optix_option *host_opt = optix_add_option(parser,
    'H', "host", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
    "Server host", "host");
optix_group_add_option(network, host_opt);

struct optix_option *port_opt = optix_add_option(parser,
    'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
    "Server port", "port");
optix_group_add_option(network, port_opt);
```

Help output:

```
usage: myapp [-h] [-H HOST] [-p PORT]

Application

Network Options:
  Configure network settings
  -H, --host HOST  Server host
  -p, --port PORT  Server port
```

## Notes

- Options not added to any group appear in the default "options" group
- Groups are displayed in the order they are created
- Groups can be used with mutually exclusive groups
