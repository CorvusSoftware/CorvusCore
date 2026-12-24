// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <filesystem>
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace corvuscore::testing {

/** Module CorvusAPI chargé comme le ferait un frontend, sur chaque plateforme. */
class ModuleLibrary {
public:
#if defined(_WIN32)
    // LoadLibrary n'accepte officiellement que `\`, alors que CMake transmet des `/`.
    explicit ModuleLibrary(const char* path)
        : handle_(LoadLibraryW(std::filesystem::path(path).make_preferred().c_str())) {}
    ~ModuleLibrary() { if (handle_) FreeLibrary(handle_); }
#else
    explicit ModuleLibrary(const char* path) : handle_(dlopen(path, RTLD_NOW | RTLD_LOCAL)) {}
    ~ModuleLibrary() { if (handle_) dlclose(handle_); }
#endif
    ModuleLibrary(const ModuleLibrary&) = delete;
    ModuleLibrary& operator=(const ModuleLibrary&) = delete;

    explicit operator bool() const { return handle_ != nullptr; }

    /** Point d'entrée exporté, ou nullptr s'il est absent du module. */
    template <typename Function>
    Function symbol(const char* name) const {
#if defined(_WIN32)
        // Le passage par void* évite l'avertissement de conversion entre types de fonctions.
        return reinterpret_cast<Function>(reinterpret_cast<void*>(GetProcAddress(handle_, name)));
#else
        return reinterpret_cast<Function>(dlsym(handle_, name));
#endif
    }

private:
#if defined(_WIN32)
    HMODULE handle_;
#else
    void* handle_;
#endif
};

}  // namespace corvuscore::testing
