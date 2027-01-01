// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix/optix_i18n.h"
#include "optix_internal.h"

#include <string.h>

#define optix_MAX_TRANSLATIONS 128

typedef struct optix_translation_entry {
    char *locale;
    char *key;
    char *translation;
    optix_allocator allocator;
    bool in_use;
} optix_translation_entry;

static optix_translation_entry translations[optix_MAX_TRANSLATIONS];
static char current_locale[32] = "en";

void optix_set_locale(const char *locale) {
    if (!locale)
        return;
    size_t len = strlen(locale);
    if (len >= sizeof(current_locale))
        len = sizeof(current_locale) - 1;
    memcpy(current_locale, locale, len);
    current_locale[len] = '\0';
}

const char *optix_get_locale(void) { return current_locale; }

const char *optix_i18n_get(const char *key) {
    if (!key)
        return "";

    for (int i = 0; i < optix_MAX_TRANSLATIONS; i++) {
        if (translations[i].in_use &&
            strcmp(translations[i].locale, current_locale) == 0 &&
            strcmp(translations[i].key, key) == 0) {
            return translations[i].translation;
        }
    }

    if (strcmp(current_locale, "en") != 0) {
        for (int i = 0; i < optix_MAX_TRANSLATIONS; i++) {
            if (translations[i].in_use &&
                strcmp(translations[i].locale, "en") == 0 &&
                strcmp(translations[i].key, key) == 0) {
                return translations[i].translation;
            }
        }
    }

    return key;
}

int optix_i18n_set(const char *locale, const char *key,
                   const char *translation) {
    if (!locale || !key || !translation)
        return -1;

    for (int i = 0; i < optix_MAX_TRANSLATIONS; i++) {
        if (translations[i].in_use &&
            strcmp(translations[i].locale, locale) == 0 &&
            strcmp(translations[i].key, key) == 0) {
            optix_free_internal(translations[i].translation,
                                &translations[i].allocator);
            translations[i].translation =
                optix_strdup(translation, &translations[i].allocator);
            if (!translations[i].translation)
                return -1;
            return 0;
        }
    }

    for (int i = 0; i < optix_MAX_TRANSLATIONS; i++) {
        if (!translations[i].in_use) {
            translations[i].allocator = *optix_resolve_allocator(NULL);
            translations[i].locale =
                optix_strdup(locale, &translations[i].allocator);
            translations[i].key = optix_strdup(key, &translations[i].allocator);
            translations[i].translation =
                optix_strdup(translation, &translations[i].allocator);
            if (!translations[i].locale || !translations[i].key ||
                !translations[i].translation) {
                optix_free_internal(translations[i].locale,
                                    &translations[i].allocator);
                optix_free_internal(translations[i].key,
                                    &translations[i].allocator);
                optix_free_internal(translations[i].translation,
                                    &translations[i].allocator);
                translations[i].locale = NULL;
                translations[i].key = NULL;
                translations[i].translation = NULL;
                memset(&translations[i].allocator, 0,
                       sizeof(translations[i].allocator));
                return -1;
            }
            translations[i].in_use = true;
            return 0;
        }
    }

    return -1;
}
