// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only

#include "engines.hpp"

#include <corvuscore/bridge.h>
#include <corvuscore/gb/core.hpp>

#include <stdexcept>

namespace corvuscore::sdk {

std::unique_ptr<Core> make_engine(int system) {
    if (system != CORVUSCORE_GB) throw std::invalid_argument("Invalid system");
    return gb::make_core(gb::HardwareModel::dmg);
}

} // namespace corvuscore::sdk
