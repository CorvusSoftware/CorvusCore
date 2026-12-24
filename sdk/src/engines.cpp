// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only

#include "engines.hpp"

#include <corvuscore/bridge.h>
#include <corvuscore/gb/core.hpp>
#include <corvuscore/gba/core.hpp>
#include <corvuscore/gbc/core.hpp>

#include <stdexcept>

namespace corvuscore::sdk {

std::unique_ptr<Core> make_engine(int system) {
    switch (system) {
    case CORVUSCORE_GB: return gb::make_core(gb::HardwareModel::dmg);
    case CORVUSCORE_GBC: return gbc::make_core();
    case CORVUSCORE_GBA: return gba::make_core();
    case CORVUSCORE_GBC_ON_GBA: return gb::make_core(gb::HardwareModel::agb);
    default: throw std::invalid_argument("Invalid system");
    }
}

} // namespace corvuscore::sdk
