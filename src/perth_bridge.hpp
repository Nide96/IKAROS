#pragma once
// Included after QuayVertex. The deck, pedestrians and road data keep
// their absolute offsets. Replace only the original bridge runs, before
// clearEastBank shifts other vertices and before any collision job starts.
namespace ik::perth_bridge {
inline void apply(const std::filesystem::path &directory, std::span<QuayVertex> vertices) {
    if (vertices.size() != 6983328)
        return; // Alternate IKP1 fixture.
    struct Range {
        unsigned first, count;
    };
    std::array<Range, 94> runs{};
    static_assert(sizeof(Range) == 8);
    const auto path = directory / "bridge.ikv";
    std::unique_ptr<gzFile_s, decltype(&gzclose)> data(gzopen(path.c_str(), "rb"), gzclose);
    auto read = [&](void *destination, size_t bytes) {
        if (!data || gzread(data.get(), destination, bytes) != int(bytes))
            throw std::runtime_error("Perth • arches absentes ou tronquées");
    };
    char magic[4];
    read(magic, 4);
    if (std::memcmp(magic, "IKV1", 4))
        throw std::runtime_error("Perth • index de pont inconnu");
    read(runs.data(), sizeof(runs));
    unsigned previous = 0, count = 0;
    uLong signature = 0;
    for (auto r : runs) {
        if (r.first < previous || r.first >= vertices.size() || !r.count || r.count % 3 || r.first % 3 ||
            r.count > vertices.size() - r.first)
            throw std::runtime_error("Perth • index de pont hors limites");
        previous = r.first + r.count;
        count += r.count;
        signature = crc32(signature, reinterpret_cast<const Bytef *>(&vertices[r.first]),
                          r.count * sizeof(QuayVertex));
    }
    if (signature != 0x749513e4 || count != 3232 * 3)
        throw std::runtime_error("Perth • géométrie source d’Elizabeth Quay incompatible");
    for (auto r : runs) {
        const auto batch = vertices.subspan(r.first, r.count);
        read(batch.data(), batch.size_bytes());
        for (const auto &v : batch) {
            if (!(v.p.x > 25.f && v.p.x < 124.f && v.p.z > -118.f && v.p.z < -40.f && v.p.y > -1.f &&
                  v.p.y < 24.f && (v.id == 0 || v.id == 9)))
                throw std::runtime_error("Perth • sommet de pont hors emprise");
        }
    }
    if (gzgetc(data.get()) != -1 || !gzeof(data.get()))
        throw std::runtime_error("Perth • données de pont invalides");
}
} // namespace ik::perth_bridge
