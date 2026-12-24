// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only

#include <corvuscore/gb/core.hpp>

#include "factory.hpp"

namespace corvuscore::gb {
std::unique_ptr<Core> make_core(HardwareModel model, std::span<const std::uint8_t> boot_rom) {
    return gameboy::make_core(model, boot_rom);
}
} // namespace corvuscore::gb
