// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

#include <corvuscore/core.hpp>

#include <memory>

namespace corvuscore::sdk {

/**
 * Moteur d'une valeur de corvuscore_system. Lève std::invalid_argument quand
 * le binaire n'embarque pas ce moteur.
 *
 * Seul lien entre le pont C et les moteurs : le SDK complet fournit les siens
 * dans engines.cpp, chaque module CorvusAPI le sien dans modules/.
 */
[[nodiscard]] std::unique_ptr<Core> make_engine(int system);

} // namespace corvuscore::sdk
