// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix/optix_version.h"
#include "optix_internal.h"

const char *optix_version_string(void) { return OPTIX_VERSION_STRING; }

void optix_version(int *major, int *minor, int *patch) {
    if (major)
        *major = OPTIX_VERSION_MAJOR;
    if (minor)
        *minor = OPTIX_VERSION_MINOR;
    if (patch)
        *patch = OPTIX_VERSION_PATCH;
}
