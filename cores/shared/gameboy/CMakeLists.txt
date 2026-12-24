# CorvusCore - CorvusSoftware
# Copyright (C) 2026 CorvusSoftware
# SPDX-License-Identifier: AGPL-3.0-only

# Moteur commun aux cœurs GB et GBC, qui n'en sont que les fabriques. Il ne
# dépend d'aucun des deux : seul `common` est au-dessous de lui.
add_library(gameboy_corvus_core STATIC src/core.cpp)
target_include_directories(gameboy_corvus_core
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PRIVATE src
)
target_link_libraries(gameboy_corvus_core PUBLIC corvuscore_common)
set_target_properties(gameboy_corvus_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# En-têtes internes, pour les fabriques et les tests de `cores/gb` et `cores/gbc`.
set(CORVUSCORE_GAMEBOY_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src"
    CACHE INTERNAL "Sources du moteur GB/GBC partagé")
