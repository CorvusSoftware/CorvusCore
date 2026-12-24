# CorvusCore - CorvusSoftware
# Copyright (C) 2026 CorvusSoftware
# SPDX-License-Identifier: AGPL-3.0-only

cmake_minimum_required(VERSION 3.22.1)
project(CorvusCore VERSION 0.16.0 LANGUAGES CXX)

# An unoptimized emulator is unusable: default to Release when this repository
# is the main project and no build type was requested.
get_property(CORVUSCORE_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(PROJECT_IS_TOP_LEVEL AND NOT CORVUSCORE_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(CORVUSCORE_BUILD_CORVUSAPI "Build CorvusAPI shared core modules" OFF)
option(CORVUSCORE_INSTALL "Install the engines, the C API and the CMake package" ${PROJECT_IS_TOP_LEVEL})
set(CORVUSCORE_SYSTEMS gb gbc gba CACHE STRING
    "Cores to build. The SDK, its CMake package and the cross-core tests need all three")
include(CTest)

if(NOT CORVUSCORE_SYSTEMS)
    message(FATAL_ERROR "CORVUSCORE_SYSTEMS is empty: expected gb, gbc or gba")
endif()
foreach(system IN LISTS CORVUSCORE_SYSTEMS)
    if(NOT system MATCHES "^(gb|gbc|gba)$")
        message(FATAL_ERROR "Unknown core in CORVUSCORE_SYSTEMS: ${system}")
    endif()
endforeach()
set(CORVUSCORE_ALL_SYSTEMS ON)
foreach(system gb gbc gba)
    if(NOT system IN_LIST CORVUSCORE_SYSTEMS)
        set(CORVUSCORE_ALL_SYSTEMS OFF)
    endif()
endforeach()
if(NOT CORVUSCORE_ALL_SYSTEMS)
    message(STATUS "Partial build (${CORVUSCORE_SYSTEMS}): no SDK, package or cross-core tests")
endif()

if(CORVUSCORE_BUILD_CORVUSAPI)
    # Each static engine is linked into its own shared CorvusAPI module.
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

add_subdirectory(cores)
add_subdirectory(sdk)


# The public MIT C ABI is independent of CorvusCore's existing SDK.
# Each core is its own shared module and exports corvus_get_api.
if(CORVUSCORE_BUILD_CORVUSAPI)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/CorvusAPI/include/corvusapi.h")
        message(FATAL_ERROR "CorvusAPI submodule missing: git submodule update --init --recursive")
    endif()
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    add_subdirectory(third_party/CorvusAPI)
    foreach(system IN LISTS CORVUSCORE_SYSTEMS)
        if(system STREQUAL "gb")
            set(system_id 0)
        elseif(system STREQUAL "gbc")
            set(system_id 1)
        else()
            set(system_id 2)
        endif()
        # Link only this system's engine: corvuscore_c_api would bring all three.
        add_library(corvus_${system} SHARED
            sdk/src/corvus_api_adapter.cpp sdk/src/modules/${system}.cpp
            $<TARGET_OBJECTS:corvuscore_bridge_objects>)
        target_compile_definitions(corvus_${system} PRIVATE CORVUS_ADAPTER_SYSTEM=${system_id})
        target_include_directories(corvus_${system} PRIVATE sdk/include sdk/src)
        target_link_libraries(corvus_${system} PRIVATE ${system}_corvus_core CorvusAPI::CorvusAPI)
        set_target_properties(corvus_${system} PROPERTIES
            CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
        target_compile_options(corvus_${system} PRIVATE ${CORVUSCORE_WARNING_OPTIONS})
    endforeach()
    if(BUILD_TESTING)
        # MSVC keeps symbols in the PDB, not in the module: no nm to read them.
        if(CMAKE_NM AND NOT MSVC)
            foreach(system IN LISTS CORVUSCORE_SYSTEMS)
                set(expected cgb)
                set(forbidden gba)
                if(system STREQUAL "gba")
                    set(expected gba)
                    set(forbidden cgb)
                endif()
                add_test(NAME corvuscore_module_engine_${system} COMMAND ${CMAKE_COMMAND}
                    -DNM=${CMAKE_NM} -DMODULE=$<TARGET_FILE:corvus_${system}>
                    -DEXPECTED=${expected} -DFORBIDDEN=${forbidden}
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/sdk/tests/module_engines.cmake")
            endforeach()
        endif()
    endif()
    # These tests load the three modules or link the full SDK.
    if(BUILD_TESTING AND CORVUSCORE_ALL_SYSTEMS)
        add_executable(corvuscore_reset_transaction_tests
            sdk/tests/reset_transaction_test.cpp sdk/src/corvus_api_adapter.cpp)
        target_compile_definitions(corvuscore_reset_transaction_tests PRIVATE CORVUS_ADAPTER_SYSTEM=2)
        target_link_libraries(corvuscore_reset_transaction_tests PRIVATE corvuscore_c_api CorvusAPI::CorvusAPI)
        target_include_directories(corvuscore_reset_transaction_tests PRIVATE cores/common/tests/support)
        target_compile_options(corvuscore_reset_transaction_tests PRIVATE ${CORVUSCORE_WARNING_OPTIONS})
        add_test(NAME corvuscore_reset_transaction COMMAND corvuscore_reset_transaction_tests)
        add_executable(corvuscore_gbc_reset_transaction_tests
            sdk/tests/reset_transaction_test.cpp sdk/src/corvus_api_adapter.cpp)
        target_compile_definitions(corvuscore_gbc_reset_transaction_tests PRIVATE CORVUS_ADAPTER_SYSTEM=1)
        target_link_libraries(corvuscore_gbc_reset_transaction_tests PRIVATE corvuscore_c_api CorvusAPI::CorvusAPI)
        target_include_directories(corvuscore_gbc_reset_transaction_tests PRIVATE cores/common/tests/support)
        target_compile_options(corvuscore_gbc_reset_transaction_tests PRIVATE ${CORVUSCORE_WARNING_OPTIONS})
        add_test(NAME corvuscore_gbc_reset_transaction COMMAND corvuscore_gbc_reset_transaction_tests)
        add_executable(corvuscore_cheats_api_tests sdk/tests/corvus_api_cheats_test.cpp)
        target_compile_features(corvuscore_cheats_api_tests PRIVATE cxx_std_20)
        target_link_libraries(corvuscore_cheats_api_tests PRIVATE CorvusAPI::CorvusAPI ${CMAKE_DL_LIBS})
        target_include_directories(corvuscore_cheats_api_tests PRIVATE
            cores/common/tests/support sdk/tests/support)
        target_compile_options(corvuscore_cheats_api_tests PRIVATE ${CORVUSCORE_WARNING_OPTIONS})
        add_dependencies(corvuscore_cheats_api_tests corvus_gb corvus_gbc corvus_gba)
        add_test(NAME corvuscore_cheats_api COMMAND corvuscore_cheats_api_tests
            "$<TARGET_FILE:corvus_gb>" "$<TARGET_FILE:corvus_gbc>" "$<TARGET_FILE:corvus_gba>")
        add_executable(corvuscore_peripherals_api_tests sdk/tests/corvus_api_peripherals_test.cpp)
        target_compile_features(corvuscore_peripherals_api_tests PRIVATE cxx_std_20)
        target_link_libraries(corvuscore_peripherals_api_tests PRIVATE CorvusAPI::CorvusAPI ${CMAKE_DL_LIBS})
        target_include_directories(corvuscore_peripherals_api_tests PRIVATE
            cores/common/tests/support sdk/tests/support)
        target_compile_options(corvuscore_peripherals_api_tests PRIVATE ${CORVUSCORE_WARNING_OPTIONS})
        add_dependencies(corvuscore_peripherals_api_tests corvus_gb corvus_gbc corvus_gba)
        add_test(NAME corvuscore_peripherals_api COMMAND corvuscore_peripherals_api_tests
            "$<TARGET_FILE:corvus_gb>" "$<TARGET_FILE:corvus_gbc>" "$<TARGET_FILE:corvus_gba>")
        add_executable(corvuscore_configuration_api_tests sdk/tests/corvus_api_configuration_test.cpp)
        target_compile_features(corvuscore_configuration_api_tests PRIVATE cxx_std_20)
        target_link_libraries(corvuscore_configuration_api_tests PRIVATE CorvusAPI::CorvusAPI ${CMAKE_DL_LIBS})
        target_include_directories(corvuscore_configuration_api_tests PRIVATE
            cores/common/tests/support sdk/tests/support)
        target_compile_options(corvuscore_configuration_api_tests PRIVATE ${CORVUSCORE_WARNING_OPTIONS})
        add_dependencies(corvuscore_configuration_api_tests corvus_gb corvus_gbc corvus_gba)
        add_test(NAME corvuscore_configuration_api COMMAND corvuscore_configuration_api_tests
            "$<TARGET_FILE:corvus_gb>" "$<TARGET_FILE:corvus_gbc>" "$<TARGET_FILE:corvus_gba>")
        add_executable(corvuscore_achievements_api_tests sdk/tests/corvus_api_achievements_test.cpp)
        target_compile_features(corvuscore_achievements_api_tests PRIVATE cxx_std_20)
        target_compile_definitions(corvuscore_achievements_api_tests PRIVATE CORVUSCORE_VERSION="${PROJECT_VERSION}")
        target_link_libraries(corvuscore_achievements_api_tests PRIVATE CorvusAPI::CorvusAPI ${CMAKE_DL_LIBS})
        target_include_directories(corvuscore_achievements_api_tests PRIVATE
            cores/common/tests/support sdk/tests/support)
        target_compile_options(corvuscore_achievements_api_tests PRIVATE ${CORVUSCORE_WARNING_OPTIONS})
        add_dependencies(corvuscore_achievements_api_tests corvus_gb corvus_gbc corvus_gba)
        add_test(NAME corvuscore_achievements_api COMMAND corvuscore_achievements_api_tests
            "$<TARGET_FILE:corvus_gb>" "$<TARGET_FILE:corvus_gbc>" "$<TARGET_FILE:corvus_gba>")
    endif()
endif()

if(CORVUSCORE_INSTALL AND CORVUSCORE_ALL_SYSTEMS)
    # find_package(CorvusCore) then link CorvusCore::corvuscore (C++)
    # or CorvusCore::corvuscore_c_api (C ABI). CorvusAPI modules are built separately.
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)
    set(CORVUSCORE_PACKAGE_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/CorvusCore")

    install(TARGETS
            corvuscore_options corvuscore_common gameboy_corvus_core gbc_hardware
            gb_corvus_core gbc_corvus_core
            gba_corvus_core corvuscore corvuscore_c_api
        EXPORT CorvusCoreTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(DIRECTORY
            cores/common/include/ cores/shared/gameboy/include/
            cores/gb/include/ cores/gbc/include/ cores/gba/include/
            sdk/include/
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(EXPORT CorvusCoreTargets
        NAMESPACE CorvusCore::
        DESTINATION "${CORVUSCORE_PACKAGE_DIR}")

    configure_package_config_file(cmake/CorvusCoreConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/CorvusCoreConfig.cmake"
        INSTALL_DESTINATION "${CORVUSCORE_PACKAGE_DIR}")
    # Pre-1.0: the C ABI and save states may change between minor versions.
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/CorvusCoreConfigVersion.cmake"
        COMPATIBILITY SameMinorVersion)
    install(FILES
            "${CMAKE_CURRENT_BINARY_DIR}/CorvusCoreConfig.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/CorvusCoreConfigVersion.cmake"
        DESTINATION "${CORVUSCORE_PACKAGE_DIR}")
    # Not CMAKE_INSTALL_DOCDIR: a parent project would redirect it to its own directory.
    install(FILES LICENSE NOTICE.md
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/CorvusCore")
endif()
