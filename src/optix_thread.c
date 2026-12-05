#include "optix/optix_thread.h"
#include "optix_internal.h"

struct optix_result *optix_parse(struct optix *parser, int argc,
                                 const char **argv);

void optix_freeze(struct optix *parser) {
    if (!parser)
        return;
    parser->frozen = true;
}

bool optix_is_frozen(const struct optix *parser) {
    if (!parser)
        return false;
    return parser->frozen;
}

struct optix_result *optix_parse_threadsafe(struct optix *parser, int argc,
                                            const char **argv) {
    if (!parser || !parser->frozen)
        return NULL;
    return optix_parse(parser, argc, argv);
}
