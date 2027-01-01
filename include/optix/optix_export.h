// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#ifndef OPTIX_EXPORT_H
#define OPTIX_EXPORT_H

/*
 * Public symbol visibility.
 *
 * Consumers of the shared library see dllimport on Windows; consumers of
 * the static library define OPTIX_STATIC_DEFINE (propagated by CMake).
 */

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(OPTIX_STATIC_DEFINE)
#define OPTIX_API
#elif defined(OPTIX_BUILDING_LIBRARY)
#define OPTIX_API __declspec(dllexport)
#else
#define OPTIX_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) && __GNUC__ >= 4
#define OPTIX_API __attribute__((visibility("default")))
#else
#define OPTIX_API
#endif

#endif /* OPTIX_EXPORT_H */
