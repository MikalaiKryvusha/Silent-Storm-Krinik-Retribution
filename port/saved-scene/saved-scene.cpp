#include "saved-scene.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <span>
#include <stdexcept>
#include <unordered_map>

namespace kr {
namespace {
using Bytes = std::span<const std::uint8_t>;
constexpr std::size_t maxChunk = 100000000; // ReadShortChunkSave
struct InvalidSave {};
void require(bool valid) { if (!valid) throw InvalidSave{}; }

template<typename T> T scalar(Bytes bytes) {
    require(bytes.size() == sizeof(T));
    T value;
    std::memcpy(&value, bytes.data(), sizeof(T));
    return value;
}

Bytes take(Bytes& bytes, std::size_t count) {
    require(count <= bytes.size());
    auto part = bytes.first(count);
    bytes = bytes.subspan(count);
    return part;
}

Bytes record(Bytes& bytes) {
    require(!bytes.empty());
    const unsigned size = bytes.front() & 1 ? scalar<std::uint32_t>(take(bytes, 4)) : take(bytes, 1).front();
    require(size / 2 <= maxChunk);
    return take(bytes, size / 2);
}

template<typename F> void each(Bytes bytes, F visit) {
    while (!bytes.empty()) {
        const auto tag = take(bytes, 1).front();
        visit(tag, record(bytes));
    }
}

Bytes field(Bytes bytes, unsigned wanted) {
    Bytes match;
    bool found = false;
    each(bytes, [&](unsigned tag, Bytes value) {
        if (tag == wanted) {
            require(!found);
            match = value;
            found = true;
        }
    });
    require(found);
    return match;
}

// Adapter for the original LSB-first prefix decoder. Literal bytes and control
// bits share one cursor, so a literal must preserve all pending control bits.
struct CBitStream {
    Bytes bytes;
    unsigned pending = 0, available = 0;
    unsigned ReadBits(unsigned bits) {
        while (available < bits) {
            pending |= unsigned(take(bytes, 1).front()) << available;
            available += 8;
        }
        const unsigned value = pending & ((1U << bits) - 1);
        pending >>= bits;
        available -= bits;
        return value;
    }
    unsigned ReadBit() { return ReadBits(1); }
    void Read(unsigned char* value, unsigned count) {
        require(count == 1);
        *value = take(bytes, 1).front();
    }
};

struct Output {
    std::vector<std::uint8_t> bytes;
    void Write(const unsigned char* value, unsigned count) {
        require(count == 1);
        bytes.push_back(*value);
    }
};

#include "saved-compression.inl"

std::vector<std::uint8_t> unpack(Bytes bytes) {
    const auto size = scalar<std::uint32_t>(take(bytes, 4));
    require(size <= maxChunk);
    CBitStream in{bytes};
    Output data;
    data.bytes.reserve(size);
    unsigned char cBuffer[1024]{};
    int nCurrent = 0;
    int nLeft = static_cast<int>(size);
#include "saved-unpack-loop.inl"
    return std::move(data.bytes);
}

constexpr std::uint32_t missionType = 0xb251121b, worldType = 0x0251101b, holderType = 0xa0562160;
constexpr std::uint32_t unitType = 0x0251101c, unitGroupType = 0x51402110, playerType = 0x02731131;
constexpr std::uint32_t waypointType = 0x52402111;
struct Object { std::uint32_t type; Bytes data; };

SavedTerrain read(Bytes file, SavedWorldIndex* worldIndex) {
    require(file.size() >= 4 && file.size() <= 3 * maxChunk);
    auto magic = scalar<std::uint32_t>(file.first(4));
    if (magic == 0x828CA022 || magic == 0x818B9F21) {
        take(file, 4);
        const auto mods = scalar<std::uint32_t>(take(file, 4));
        take(file, 320 * 200 * 4);
        for (unsigned i = 0; i < mods; ++i) record(file);
    }
    std::array<Bytes, 5> sections{};
    std::array<bool, 5> present{};
    each(file, [&](unsigned tag, Bytes value) {
        if (tag < sections.size()) {
            require(!present[tag]);
            present[tag] = true;
            sections[tag] = value;
        }
    });
    require(present[0] && present[1] && present[2]);
    if (present[4]) require(scalar<std::uint32_t>(sections[4]) <= 1);
    std::array<std::vector<std::uint8_t>, 3> buffers;
    if (present[3]) {
        require(sections[3].size() == 3 && std::memcmp(sections[3].data(), "A3", 3) == 0);
        for (unsigned i = 0; i < 3; ++i) {
            buffers[i] = unpack(sections[i]);
            sections[i] = buffers[i];
        }
    }
    std::unordered_map<std::uint32_t, Object> objects;
    auto table = sections[0];
    while (!table.empty()) {
        const auto type = scalar<std::uint32_t>(take(table, 4));
        const auto address = scalar<std::uint32_t>(take(table, 4));
        const bool valid = take(table, 1).front() != 0;
        require(objects.emplace(address, Object{valid ? type : 0, {}}).second);
    }
    each(sections[2], [&](unsigned tag, Bytes entry) {
        if (tag != 1) return;
        const auto ref = scalar<std::uint32_t>(field(entry, 0));
        auto it = objects.find(ref);
        if (it == objects.end()) return;
        const auto type = it->second.type;
        if (type == missionType || type == worldType || type == holderType ||
            (worldIndex && (type == unitGroupType || type == playerType || type == waypointType))) {
            require(it->second.data.data() == nullptr);
            it->second.data = field(entry, 1);
        }
    });
    auto body = [&](Bytes ref, std::uint32_t expected) {
        const auto it = objects.find(scalar<std::uint32_t>(ref));
        require(it != objects.end() && it->second.type == expected && !it->second.data.empty());
        return it->second.data;
    };
    Bytes mission;
    each(field(sections[1], 2), [&](unsigned tag, Bytes ref) {
        if (tag != 1) return;
        const auto it = objects.find(scalar<std::uint32_t>(ref));
        if (it != objects.end() && it->second.type == missionType) {
            require(mission.empty());
            mission = body(ref, missionType);
        }
    });
    const auto world = body(field(field(mission, 1), 10), worldType);
    const auto terrain = field(body(field(world, 25), holderType), 1);
    SavedTerrain out;
    out.variant = scalar<std::uint32_t>(field(mission, 3));
    out.width = scalar<int>(field(terrain, 1));
    out.height = scalar<int>(field(terrain, 2));
    require(out.width > 0 && out.width <= 512 && out.height > 0 && out.height <= 512);
    const std::size_t samples = (out.width + 1) * (out.height + 1);
    auto grid = [&](unsigned tag, unsigned stride) {
        const auto array = field(terrain, tag);
        require(scalar<int>(field(array, 1)) == out.width + 1 && scalar<int>(field(array, 2)) == out.height + 1);
        const auto raw = field(array, 3);
        require(raw.size() == samples * stride);
        return raw;
    };
    auto h = grid(5, 2), t = grid(4, 1), bgra = grid(11, 4);
    out.heights.resize(samples);
    std::memcpy(out.heights.data(), h.data(), h.size());
    out.tiles.assign(t.begin(), t.end());
    // STerrainInfo tag 8. The native DrawSpots pass traverses this ordered vector.
    if (worldIndex) each(field(terrain, 8), [&](unsigned tag, Bytes entry) {
        require(tag == 1);
        const auto xy = scalar<std::array<float, 2>>(field(entry, 3));
        const auto size = scalar<std::array<float, 2>>(field(entry, 4));
        TerrainSpot spot{scalar<int>(field(field(entry, 2), 1)), xy[0], xy[1], size[0], size[1],
                         scalar<float>(field(entry, 5))};
        require(std::isfinite(spot.x) && std::isfinite(spot.y) && std::isfinite(spot.width) &&
                std::isfinite(spot.height) && std::isfinite(spot.angle));
        out.spots.push_back(spot);
    });
    out.average.resize(samples);
    for (std::size_t i = 0; i < samples; i++) out.average[i] = {bgra[i*4+2], bgra[i*4+1], bgra[i*4], bgra[i*4+3]};
    each(field(terrain, 3), [&](unsigned tag, Bytes entry) {
        require(tag == 1 && out.holes.size() < 256);
        TerrainHole hole;
        hole.height = scalar<int>(field(entry, 1));
        const auto visible = scalar<std::uint8_t>(field(entry, 2));
        require(visible <= 1);
        hole.visible = visible != 0;
        const auto points = field(entry, 4);
        const auto length = scalar<std::uint32_t>(field(points, 1));
        require(length >= 3 && length <= 4096);
        auto coords = field(points, 2);
        require(coords.size() == length * 8);
        for (unsigned i = 0; i < length; ++i) {
            const auto x = scalar<float>(take(coords, 4)), y = scalar<float>(take(coords, 4));
            require(std::isfinite(x) && std::isfinite(y));
            hole.polygon.push_back({x,y});
        }
        out.holes.push_back(std::move(hole));
    });
    if (worldIndex) {
        // [TESTED: 2026-12-10 · both intro world indices in Chromium · testcases/reports/2026-12-10_browser_main_menu.md]
        // CWorld tags 36 and 43 contain unit groups and the case-normalized name map.
        SavedWorldIndex index;
        // CWorld::FetchDeployWaypoints looks up the lower-case key in CWorld's waypoint holder.
        auto waypoints = field(field(world, 2), 2);
        while (!waypoints.empty()) {
            require(take(waypoints, 1).front() == 1);
            const auto key = record(waypoints);
            require(take(waypoints, 1).front() == 2);
            const auto reference = record(waypoints);
            if (!scalar<std::uint32_t>(reference)) continue;
            const auto waypoint = body(reference, waypointType);
            const auto position = scalar<std::array<float, 3>>(field(waypoint, 5));
            require(std::all_of(position.begin(), position.end(), [](float v) { return std::isfinite(v); }));
            const std::string name(reinterpret_cast<const char*>(key.data()), key.size());
            require(index.waypointPositions.emplace(SavedWorldIndex::unitKey(name), position).second);
            if (name == "unithero") {
                require(!index.heroDeployPlace);
                index.heroDeployPlace = scalar<std::uint32_t>(field(field(waypoint, 3), 1));
            }
        }
        const auto isUnit = [&](std::uint32_t ref) {
            const auto found = objects.find(ref);
            return found != objects.end() && found->second.type == unitType;
        };
        each(field(world, 36), [&](unsigned tag, Bytes ref) {
            require(tag == 1);
            const auto group = body(ref, unitGroupType);
            const int id = scalar<int>(field(group, 2));
            const auto [entry, inserted] = index.unitGroups.emplace(id, std::vector<std::uint32_t>{});
            require(inserted);
            each(field(field(group, 3), 2), [&](unsigned unitTag, Bytes unit) {
                const auto ref = scalar<std::uint32_t>(unit);
                require(unitTag == 1 && isUnit(ref));
                entry->second.push_back(ref);
            });
        });
        each(field(field(world, 1), 3), [&](unsigned tag, Bytes ref) {
            require(tag == 1);
            const auto player = body(ref, playerType);
            const int id = scalar<int>(field(player, 4));
            const auto [entry, inserted] = index.playerUnits.try_emplace(id);
            if (!inserted) return; // GetPlayerByID selects the first matching scenario player.
            each(field(field(player, 1), 5), [&](unsigned unitTag, Bytes unit) {
                const auto ref = scalar<std::uint32_t>(unit);
                require(unitTag == 1 && isUnit(ref));
                entry->second.push_back(ref);
            });
        });
        auto names = field(world, 43);
        while (!names.empty()) {
            require(take(names, 1).front() == 1);
            const auto name = record(names);
            require(take(names, 1).front() == 2);
            const auto ref = scalar<std::uint32_t>(record(names));
            if (!name.empty() && isUnit(ref)) {
                const auto key = std::string(reinterpret_cast<const char*>(name.data()), name.size());
                require(index.namedUnits.emplace(key, ref).second);
            }
        }
        *worldIndex = std::move(index);
    }
    return out;
}
}

bool readSavedTerrain(const std::uint8_t* file, std::size_t length, SavedTerrain& output, SavedWorldIndex* worldIndex) {
    if (!file || !length) return false;
    try { output = read(Bytes(file, length), worldIndex); }
    catch (const InvalidSave&) { return false; }
    return true;
}
}
