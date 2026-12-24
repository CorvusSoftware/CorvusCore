// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

#include <corvuscore/core.hpp>
#include <corvuscore/gb/hardware_mode.hpp>

#include <cstdint>
#include <memory>
#include <span>

namespace corvuscore::gameboy {

/**
 * Fabrique du moteur partagé, réservée aux cœurs GB et GBC. Un consommateur
 * passe par corvuscore/gb/core.hpp ou corvuscore/gbc/core.hpp.
 */
[[nodiscard]] std::unique_ptr<Core> make_core(gb::HardwareModel model, std::span<const std::uint8_t> boot_rom);

} // namespace corvuscore::gameboy
