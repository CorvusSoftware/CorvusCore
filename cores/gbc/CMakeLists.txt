# CorvusCore - CorvusSoftware
# Copyright (C) 2026 CorvusSoftware
# SPDX-License-Identifier: AGPL-3.0-only

add_library(gbc_corvus_core STATIC src/factory.cpp)
target_include_directories(gbc_corvus_core
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PRIVATE ${CORVUSCORE_GAMEBOY_SOURCE_DIR}
)
target_link_libraries(gbc_corvus_core PUBLIC gameboy_corvus_core)
set_target_properties(gbc_corvus_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Ancien nom des composants CGB, aujourd'hui dans le moteur partagé. Il est
# exporté par le paquet CMake et cité par CorvusRetro : le garder.
add_library(gbc_hardware INTERFACE)
target_link_libraries(gbc_hardware INTERFACE gameboy_corvus_core)

if(BUILD_TESTING)
    add_executable(gbc_corvus_core_tests tests/gbc_hardware_test.cpp)
    target_include_directories(gbc_corvus_core_tests PRIVATE
        ${CORVUSCORE_GAMEBOY_SOURCE_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/../common/tests/support
    )
    target_link_libraries(gbc_corvus_core_tests PRIVATE gbc_corvus_core)
    add_test(NAME gbc_corvus_core COMMAND gbc_corvus_core_tests)
endif()
