---
title: "Extra Validators API Reference"
description: "Built-in validators for range checking and pattern matching."
---

# Extra Validators API Reference

Built-in validators for range checking and pattern matching.

## Range Validators

### `optix_validate_int_range`

```c
bool optix_validate_int_range(const char *value, char *error_buf,
                                 size_t error_buf_size);
```

Range validator for integers. Checks that the parsed integer value is within the range configured on the option via `optix_option_set_range_int()`. Returns true if valid.

### `optix_validate_float_range`

```c
bool optix_validate_float_range(const char *value, char *error_buf,
                                   size_t error_buf_size);
```

Range validator for floats. Checks that the parsed float value is within the range configured on the option via `optix_option_set_range_float()`. Returns true if valid.

## Pattern Validator

### `optix_validate_pattern`

```c
bool optix_validate_pattern(const char *value, char *error_buf,
                               size_t error_buf_size);
```

Pattern validator using glob-style matching. Supports `?` (any single character) and `*` (any sequence). The pattern is read from the option's pattern field set via `optix_option_set_pattern()`. Returns true if valid.

## Convenience Configuration Functions

### `optix_option_set_range_int`

```c
void optix_option_set_range_int(struct optix_option *option,
                                   int min_val, int max_val);
```

Configure integer range constraints and attach the range validator.

### `optix_option_set_range_float`

```c
void optix_option_set_range_float(struct optix_option *option,
                                     float min_val, float max_val);
```

Configure float range constraints and attach the range validator.

### `optix_option_set_pattern`

```c
void optix_option_set_pattern(struct optix_option *option,
                                 const char *pattern);
```

Configure a glob pattern constraint and attach the pattern validator.

## Non-empty Validator

### `optix_validate_nonempty`

```c
bool optix_validate_nonempty(const char *value, char *error_buf,
                                size_t error_buf_size);
```

Validates that a string is not empty. Returns true if the string has content.
