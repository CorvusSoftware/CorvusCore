// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only

#include <corvuscore/gbc/core.hpp>

#include "factory.hpp"

namespace corvuscore::gbc {
std::unique_ptr<Core> make_core(std::span<const std::uint8_t> boot_rom) {
    return gameboy::make_core(gb::HardwareModel::cgb, boot_rom);
}
} // namespace corvuscore::gbc
