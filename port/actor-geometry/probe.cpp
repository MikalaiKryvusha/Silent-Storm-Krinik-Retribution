#include "actor-geometry.h"

#include <cstdio>
#include <fstream>
#include <iterator>

namespace {
template <class T>
void hex(const T& value)
{
    const auto* bytes = reinterpret_cast<const unsigned char*>(&value);
    for (std::size_t i = 0; i < sizeof(value); ++i) std::printf("%02x", static_cast<unsigned>(bytes[i]));
}
}

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) return 2;
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    kr::ActorPart part;
    part.indices = {17};
    if (!kr::decodeActorPart(bytes.data(), bytes.size(), 46, part)) {
        return part.vertices.empty() && part.indices == std::vector<std::uint16_t>{17} ? 3 : 4;
    }
    std::printf("%u %u\n", static_cast<unsigned>(part.vertices.size()), static_cast<unsigned>(part.indices.size()));
    for (const auto& v : part.vertices) {
        for (auto f : v.position) hex(f);
        for (auto f : v.normal) hex(f);
        for (auto f : v.uv) hex(f);
        for (auto f : v.weights) hex(f);
        for (auto b : v.bones) hex(b);
    }
    for (auto i : part.indices) hex(i);
    std::putchar('\n');
}
