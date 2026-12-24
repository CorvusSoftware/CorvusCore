// CorvusCore - CorvusSoftware
// Copyright (C) 2026 CorvusSoftware
// SPDX-License-Identifier: AGPL-3.0-only
#include <corvusapi.h>
#include <synthetic_roms.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <span>
#include <string_view>
#include <vector>

/* Capteurs et vibration vus par un frontend : les trois vrais modules, des ROMs
 * synthétiques originales qui lisent leur cartouche comme le font les jeux et
 * recopient chaque mesure en RAM, relue par l'extension mémoire des succès. */
namespace {
void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL %s\n", message);
        std::exit(1);
    }
}

unsigned callbacks = 0;
void video(void*, const uint32_t*, uint32_t, uint32_t, size_t) { ++callbacks; }
void audio(void*, const int16_t*, size_t) { ++callbacks; }

struct Module {
    void* library;
    corvus_core_api base{};
    corvus_peripherals_api io{};
    corvus_subsystem_api link{};
    corvus_achievements_api memory{};

    explicit Module(const char* path) : library(dlopen(path, RTLD_NOW | RTLD_LOCAL)) {
        check(library, "module opens");
        const auto get_base = reinterpret_cast<corvus_get_api_fn>(dlsym(library, CORVUS_CORE_ENTRYPOINT));
        const auto get_io =
            reinterpret_cast<corvus_get_peripherals_api_fn>(dlsym(library, CORVUS_PERIPHERALS_ENTRYPOINT));
        const auto get_link = reinterpret_cast<corvus_get_subsystem_api_fn>(dlsym(library, CORVUS_SUBSYSTEM_ENTRYPOINT));
        const auto get_memory =
            reinterpret_cast<corvus_get_achievements_api_fn>(dlsym(library, CORVUS_ACHIEVEMENTS_ENTRYPOINT));
        check(get_base && get_io && get_link && get_memory, "entrypoints present");

        struct Extended {
            corvus_peripherals_api api;
            std::array<unsigned char, 32> tail;
        } out, before;
        std::memset(&out, 0x5a, sizeof(out));
        out.api.struct_size = sizeof(out);
        std::memcpy(&before, &out, sizeof(out));
        check(!get_io(2, &out.api) && !get_io(1, nullptr) && std::memcmp(&before, &out, sizeof(out)) == 0,
              "unknown version and null output write nothing");
        out.api.struct_size = sizeof(out.api) - 1;
        std::memcpy(&before, &out, sizeof(out));
        check(!get_io(1, &out.api) && std::memcmp(&before, &out, sizeof(out)) == 0, "short output writes nothing");
        out.api.struct_size = sizeof(out);
        check(get_io(1, &out.api) && out.api.api_version == 1 && out.api.struct_size == sizeof(out.api) &&
                  out.tail == before.tail,
              "bounded negotiation preserves host tail");
        io = out.api;
        check(io.sensors && io.set_sensor && io.rumble, "complete optional API");
        base.struct_size = sizeof(base);
        link.struct_size = sizeof(link);
        memory.struct_size = sizeof(memory);
        check(get_base(0, &base) && get_link(1, &link) && get_memory(1, &memory), "other interfaces negotiated");
    }
    ~Module() { dlclose(library); }
};

std::vector<uint8_t> gba_rom(std::string_view code, std::span<const uint32_t> program) {
    auto rom = corvuscore::testing::minimal_gba_rom();
    for (size_t index = 0; index < program.size(); ++index)
        for (unsigned byte = 0; byte < 4; ++byte)
            rom[4 * index + byte] = static_cast<uint8_t>(program[index] >> (8 * byte));
    std::copy(code.begin(), code.end(), rom.begin() + 0xac);
    return rom;
}

/* Boktai : compte sans fin les impulsions avant le comparateur solaire. */
std::vector<uint8_t> solar_rom() {
    constexpr uint32_t program[]{0xe59f0054, 0xe3a02403, 0xe3a01001, 0xe1c010b4, 0xe3a01007, 0xe1c010b2,
                                 0xe3a01002, 0xe1c010b0, 0xe3a01000, 0xe1c010b0, 0xe3a03000, 0xe3a01001,
                                 0xe1c010b0, 0xe3a01000, 0xe1c010b0, 0xe1d010b0, 0xe3110008, 0x1a000002,
                                 0xe2833001, 0xe3530c01, 0x1afffff5, 0xe5c23000, 0xeaffffee, 0x080000c4};
    return gba_rom("U3IE", program);
}
/* WarioWare: Twisted! : lit sans fin le flux du gyroscope ; A commande le moteur. */
std::vector<uint8_t> gyro_rom() {
    constexpr uint32_t program[]{0xe59f0068, 0xe3a02403, 0xe59f6064, 0xe3a01001, 0xe1c010b4, 0xe3a0100b,
                                 0xe1c010b2, 0xe1d670b0, 0xe2277001, 0xe2077001, 0xe1a07187, 0xe3871003,
                                 0xe1c010b0, 0xe3871002, 0xe1c010b0, 0xe3a03000, 0xe3a04010, 0xe1d050b0,
                                 0xe1c070b0, 0xe1a05125, 0xe2055001, 0xe1853083, 0xe3871002, 0xe1c010b0,
                                 0xe2544001, 0x1afffff6, 0xe1c230b0, 0xeaffffea, 0x080000c4, 0x04000130};
    return gba_rom("RZWE", program);
}
/* Yoshi Topsy-Turvy : lance sans fin une mesure et recopie X puis Y. */
std::vector<uint8_t> gba_tilt_rom() {
    constexpr uint32_t program[]{0xe59f0038, 0xe3a02403, 0xe3a01055, 0xe5c01000, 0xe3a010aa, 0xe5c01100,
                                 0xe5d01200, 0xe5c21000, 0xe5d01300, 0xe201100f, 0xe5c21001, 0xe5d01400,
                                 0xe5c21002, 0xe5d01500, 0xe5c21003, 0xeafffff1, 0x0e008000};
    return gba_rom("KYGE", program);
}
std::vector<uint8_t> game_boy_rom(uint8_t cartridge, std::span<const uint8_t> program) {
    auto rom = corvuscore::testing::minimal_game_boy_rom();
    rom[0x101] = 0x50;
    rom[0x147] = cartridge;
    std::copy(program.begin(), program.end(), rom.begin() + 0x150);
    return rom;
}
/* MBC7 : ouvre les registres, puis verrouille sans fin X et Y et les recopie en C000. */
std::vector<uint8_t> mbc7_rom() {
    constexpr uint8_t program[]{0x3e, 0x0a, 0xea, 0x00, 0x00, 0x3e, 0x40, 0xea, 0x00, 0x40,  // 0A->0000, 40->4000
                                0x3e, 0x55, 0xea, 0x00, 0xa0, 0x3e, 0xaa, 0xea, 0x10, 0xa0,  // 55->A000, AA->A010
                                0xfa, 0x20, 0xa0, 0xea, 0x00, 0xc0, 0xfa, 0x30, 0xa0, 0xea, 0x01, 0xc0,
                                0xfa, 0x40, 0xa0, 0xea, 0x02, 0xc0, 0xfa, 0x50, 0xa0, 0xea, 0x03, 0xc0,
                                0x18, 0xdc};  // jr vers 55->A000
    return game_boy_rom(0x22, program);
}
/* MBC5 Rumble : recopie sans fin le bouton A sur le bit 3 de 4000, le moteur. */
std::vector<uint8_t> mbc5_rumble_rom() {
    constexpr uint8_t program[]{0x3e, 0x10, 0xe0, 0x00, 0xf0, 0x00, 0x2f, 0xe6, 0x01,  // A = 1 si pressé
                                0xcb, 0x37, 0x0f, 0xea, 0x00, 0x40, 0x18, 0xf3};       // swap, rrca -> 08
    return game_boy_rom(0x1c, program);
}

corvus_game game(const std::vector<uint8_t>& rom) {
    corvus_game value{};
    value.struct_size = sizeof(value);
    value.rom_data = rom.data();
    value.rom_size = rom.size();
    return value;
}

/* Une session d'un module, avec ce que la cartouche a mesuré. */
class Session {
public:
    Session(Module& module, unsigned system) : m(module), result_(system == 2 ? 0U : 0xc000U) {
        corvus_host host{};
        host.struct_size = sizeof(host);
        host.video_frame = video;
        host.audio_frames = audio;
        core = m.base.create(&host);
        check(core, "instance created");
    }
    ~Session() { m.base.destroy(core); }
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    void load(const std::vector<uint8_t>& rom) {
        const auto content = game(rom);
        m.base.unload_game(core);
        check(m.base.load_game(core, &content), "content loaded");
    }
    // Deux images : la première peut finir au milieu d'une copie.
    void advance() { check(m.base.run_frame(core) && m.base.run_frame(core), "two frames advance"); }
    int measured(unsigned index = 0) {
        std::array<uint8_t, 2> bytes{};
        check(m.memory.read_memory(core, result_ + 2 * index, bytes.data(), 2) == 2, "measure readable");
        return bytes[0] | bytes[1] << 8;
    }
    int measure(uint32_t sensor, int32_t x, int32_t y = 0, unsigned index = 0) {
        const auto before = callbacks;
        check(m.io.set_sensor(core, 0, sensor, x, y) && callbacks == before, "reading accepted without callback");
        advance();
        return measured(index);
    }

    Module& m;
    void* core;

private:
    uint32_t result_;
};

constexpr uint32_t all_sensors[]{CORVUS_SENSOR_LIGHT, CORVUS_SENSOR_ROTATION, CORVUS_SENSOR_TILT};
constexpr uint32_t full_scale = CORVUS_PERIPHERALS_FULL_SCALE;

void check_unavailable(Session& s, uint32_t player, const char* message) {
    const auto& io = s.m.io;
    check(!io.sensors(s.core, player) && !io.rumble(s.core, player), message);
    for (const auto sensor : all_sensors) check(!io.set_sensor(s.core, player, sensor, 1, 1), message);
}

/* Une cartouche n'annonce et n'accepte que ses propres capteurs. */
void check_only(Session& s, uint32_t expected) {
    const auto& io = s.m.io;
    check(io.sensors(s.core, 0) == expected, "exact cartridge sensors");
    for (const auto sensor : all_sensors) {
        const bool present = (expected & sensor) != 0;
        check((io.set_sensor(s.core, 0, sensor, 0, 0) != 0) == present, "only present sensors accepted");
        if (!present) check(s.m.base.last_error(s.core)[0] != 0, "refusal has a reason");
    }
    for (const uint32_t invalid : {0U, 7U, 1U << 3, 1U << 31})
        check(!io.set_sensor(s.core, 0, invalid, 32767, 32767), "invalid sensor selector refused");
    check_unavailable(s, 1, "solo session has one slot");
}

/* Mesures gardées au reset et aux états, oubliées par un nouveau jeu. */
void check_lifetime(Session& s, const std::vector<uint8_t>& rom, uint32_t sensor, int rest, int full) {
    check(s.measure(sensor, 32767) == full, "full-scale reading");
    std::vector<uint8_t> state(s.m.base.serialize_size(s.core));
    check(!state.empty() && s.m.base.serialize(s.core, state.data(), state.size()), "state saved");
    check(s.m.base.reset(s.core), "reset");
    s.advance();
    check(s.measured() == full, "reading survives reset");
    check(s.measure(sensor, 0) == rest, "back to rest");
    check(s.m.base.unserialize(s.core, state.data(), state.size()), "state restored");
    s.advance();
    check(s.measured() == rest, "state restoration keeps the current reading");
    check(s.measure(sensor, 32767) == full, "reading updated after restoration");
    s.load(rom);
    s.advance();
    check(s.measured() == rest, "new content starts at rest");
}

void check_rumble(Session& s) {
    const auto& m = s.m;
    s.advance();
    check(!m.io.rumble(s.core, 0), "motor stopped at start");
    m.base.set_button(s.core, 0, CORVUS_BUTTON_A, 1);
    s.advance();
    const auto before = callbacks;
    check(m.io.rumble(s.core, 0) == full_scale && m.io.rumble(s.core, 0) == full_scale && callbacks == before,
          "motor running, reading is pure");
    m.base.set_button(s.core, 0, CORVUS_BUTTON_A, 0);
    s.advance();
    check(!m.io.rumble(s.core, 0), "motor stopped by the game");
    m.base.set_button(s.core, 0, CORVUS_BUTTON_A, 1);
    s.advance();
    check(m.io.rumble(s.core, 0) == full_scale, "motor restarted");
    m.base.unload_game(s.core);
    check_unavailable(s, 0, "unload stops everything");
}

/* Deux consoles reliées : capteurs et moteurs indépendants. */
void check_pair(Session& s, const std::vector<uint8_t>& rom, uint32_t sensor) {
    const auto& m = s.m;
    const std::array<corvus_game, 2> pair{game(rom), game(rom)};
    m.base.unload_game(s.core);
    check(m.link.load(s.core, "corvus.link.two_player", pair.data(), pair.size()), "pair loaded");
    for (const uint32_t player : {0U, 1U}) {
        check(m.io.sensors(s.core, player) == sensor, "sensors of each player");
        if (sensor) check(m.io.set_sensor(s.core, player, sensor, 32767, 0), "reading of each player");
    }
    check_unavailable(s, 2, "third player absent");
}
void check_pair_rumble(Session& s, const std::vector<uint8_t>& rom, uint32_t sensor) {
    const auto& m = s.m;
    check_pair(s, rom, sensor);
    m.base.set_button(s.core, 1, CORVUS_BUTTON_A, 1);
    s.advance();
    check(!m.io.rumble(s.core, 0) && m.io.rumble(s.core, 1) == full_scale, "only the second player's motor runs");
}

void game_boy_test(const char* path, unsigned system) {
    Module m(path);
    Session s(m, system);
    check_unavailable(s, 0, "nothing without content");

    s.load(corvuscore::testing::minimal_game_boy_rom());
    check_only(s, 0);

    const auto tilt = mbc7_rom();
    s.load(tilt);
    check_only(s, CORVUS_SENSOR_TILT);
    // 81D0h au repos, 70h par g ; les deux axes baissent dans le sens positif.
    s.advance();
    check(s.measured(0) == 0x81d0 && s.measured(1) == 0x81d0, "MBC7 at rest");
    check(s.measure(CORVUS_SENSOR_TILT, -32768) == 0x8240 && s.measured(1) == 0x81d0, "MBC7 tilted left");
    check(s.measure(CORVUS_SENSOR_TILT, 0, INT32_MAX, 1) == 0x8160 && s.measured(0) == 0x81d0,
          "MBC7 tilted away, clamped");
    check_lifetime(s, tilt, CORVUS_SENSOR_TILT, 0x81d0, 0x8160);
    check_pair(s, tilt, CORVUS_SENSOR_TILT);

    const auto rumble = mbc5_rumble_rom();
    s.load(rumble);
    check_only(s, 0);
    check_rumble(s);
    check_pair_rumble(s, rumble, 0);
}

void gba_test(const char* path) {
    Module m(path);
    Session s(m, 2);
    check_unavailable(s, 0, "nothing without content");

    s.load(corvuscore::testing::minimal_gba_rom());
    check_only(s, 0);

    // Valeurs de GBATEK : E8h dans l'obscurité, 50h en plein soleil.
    const auto solar = solar_rom();
    s.load(solar);
    check_only(s, CORVUS_SENSOR_LIGHT);
    check(s.measure(CORVUS_SENSOR_LIGHT, INT32_MIN) == 0xe8 && s.measure(CORVUS_SENSOR_LIGHT, INT32_MAX) == 0x50,
          "light clamped to darkness and full sun");
    const auto half = s.measure(CORVUS_SENSOR_LIGHT, 16384);
    check(half == 0x9c, "half light");
    check_lifetime(s, solar, CORVUS_SENSOR_LIGHT, 0xe8, 0x50);

    // 6C0h au repos, 9E3h et 354h en rotation brutale.
    const auto gyro = gyro_rom();
    s.load(gyro);
    check_only(s, CORVUS_SENSOR_ROTATION);
    check(s.measure(CORVUS_SENSOR_ROTATION, INT32_MIN) == 0x354, "fastest anticlockwise rotation");
    check_lifetime(s, gyro, CORVUS_SENSOR_ROTATION, 0x6c0, 0x9e3);
    check_rumble(s);
    check_pair_rumble(s, gyro, CORVUS_SENSOR_ROTATION);

    // 392h et 3A0h au repos, E0h par g.
    const auto tilt = gba_tilt_rom();
    s.load(tilt);
    check_only(s, CORVUS_SENSOR_TILT);
    check(s.measure(CORVUS_SENSOR_TILT, 0, INT32_MIN, 1) == 0x3a0 - 0xe0 && s.measured(0) == 0x392,
          "GBA tilt on the second axis");
    check_lifetime(s, tilt, CORVUS_SENSOR_TILT, 0x392, 0x392 + 0xdf);
}
}  // namespace

int main(int argc, char** argv) {
    check(argc == 4, "three module paths");
    game_boy_test(argv[1], 0);
    game_boy_test(argv[2], 1);
    gba_test(argv[3]);
    std::puts("PASS sensors and rumble negotiation, units, lifetime and players");
}
