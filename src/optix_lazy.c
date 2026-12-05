#include "optix_internal.h"

void optix_option_set_lazy_default(struct optix_option *option,
                                   optix_lazy_default_fn fn, void *user_data) {
    if (!optix_option_is_mutable(option))
        return;
    option->lazy_default_fn = fn;
    option->lazy_default_data = user_data;
}
