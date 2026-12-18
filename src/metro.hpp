#pragma once
// Included after CollisionMesh. The core stays resident. The archive is seekable
// so a replay, a new launch site or a fast dive never depends on GPU residency.
namespace ik {
struct District : Bounds {
    unsigned layer, count, bytes, part = 0;
    std::streamoff offset;
    float distance2(F p) const {
        auto q = p - glm::clamp(p, lo, hi);
        return glm::dot(q, q);
    }
};
struct Car {
    F center, direction;
    float start, period, speed;
    static constexpr int size = 288;
    // IKS3 uses the sign bit to distinguish barges without changing
    // the packed 36-byte trajectory record used by earlier maps.
    bool barge() const { return speed < 0.f; }
    F shift(double seconds) const {
        return direction * float(std::fmod(start + seconds * std::abs(speed), period) - start);
    }
    bool touches(V p, double seconds, double radius, V *normal = nullptr) const {
        V delta = p - V(center + shift(seconds));
        double along = delta.x * direction.x + delta.z * direction.z;
        double across = delta.z * direction.x - delta.x * direction.z;
        double halfLength = barge() ? 11.5 : 2.24, halfWidth = barge() ? 2.48 : .99;
        if (!(abs(along) < halfLength + radius && abs(across) < halfWidth + radius))
            return false;
        double top = barge() ? (along < -4.8 && along > -9.3 ? 3.46 : 2.18) : .79;
        double bottom = barge() ? -.1 : -.79;
        double y = barge() ? delta.y : delta.y - along * direction.y;
        if (!(y < top + radius && y > bottom - radius))
            return false;
        if (normal) {
            // Closest face of the existing box, including the road gradient.
            double dx = halfLength - abs(along), dz = halfWidth - abs(across);
            V axis(direction.x, 0, direction.z);
            if (min(top - y, y - bottom) < min(dx, dz)) {
                V n = barge() ? up : glm::normalize(up - double(direction.y) * axis);
                *normal = top - y < y - bottom ? n : -n;
            } else if (dx < dz)
                *normal = along < 0 ? -axis : axis;
            else
                *normal = glm::cross(axis, up) * (across < 0 ? -1. : 1.);
        }
        return true;
    }
};
static_assert(sizeof(Car) == 36);
class Metro {
    // Rendering (including the camera probe) and the 480 Hz flight thread
    // share the block index. Only the short seek/read pair holds the file lock.
    mutable std::mutex cacheGuard, fileGuard;
    mutable std::ifstream file;
    mutable std::vector<std::ifstream> chunks;
    std::array<std::vector<QuayVertex>, 3> trees;
    void read(void *dst, size_t size) const {
        if (!file.read(static_cast<char *>(dst), size))
            throw std::runtime_error("Carte • secteur absent ou tronqué");
    }
    void inflateBlock(void *dst, size_t bytes, unsigned packed, std::streamoff at = -1,
                      unsigned part = 0) const {
        std::vector<unsigned char> data(packed);
        {
            std::lock_guard lock(fileGuard);
            auto &stream = part ? chunks.at(part - 1) : file;
            if (at >= 0)
                stream.seekg(at);
            if (!stream.read(reinterpret_cast<char *>(data.data()), packed))
                throw std::runtime_error("Carte • lecture du bloc impossible");
        }
        uLongf length = bytes;
        if (uncompress(static_cast<Bytef *>(dst), &length, data.data(), packed) != Z_OK || length != bytes)
            throw std::runtime_error("Carte • données de secteur invalides");
    }
    struct Local {
        unsigned index;
        std::unique_ptr<CollisionMesh> mesh;
    };
    mutable std::vector<Local> nearby;
    mutable std::vector<unsigned> traffic;
    mutable F anchor{1e8f};
    // Keep an overlap on every side of the active cell. Use actual triangle
    // bounds, never the block's centre, for roofs crossing a seam.
    void focus(F p) const {
        if (glm::all(glm::lessThan(glm::abs(p - anchor), F(48.f))))
            return;
        anchor = p;
        std::vector<Local> next;
        Bounds box{p - F(88, 2000, 88), p + F(88, 2000, 88)};
        for (unsigned i = 0; i < blocks.size(); ++i) {
            if (!blocks[i].overlaps(box))
                continue;
            Local slot{i, nullptr};
            for (auto &old : nearby)
                if (old.index == i)
                    slot.mesh = std::move(old.mesh);
            next.push_back(std::move(slot));
        }
        nearby.swap(next);
        traffic.clear();
        for (unsigned i = 0; i < cars.size(); ++i) {
            const auto &c = cars[i];
            if (horiz(V(c.center - p)) < c.period + 100.)
                traffic.push_back(i);
        }
    }
    const CollisionMesh &physics(Local &s) const {
        if (!s.mesh) {
            auto mesh = std::make_unique<CollisionMesh>();
            mesh->vertices = load(s.index);
            mesh->buildIndex();
            s.mesh = std::move(mesh);
        }
        return *s.mesh;
    }

  public:
    bool paris = false;
    const auto &treeModels() const { return trees; }
    std::vector<District> blocks;
    std::vector<Car> cars;
    std::vector<F> lampPositions;
    std::vector<QuayVertex> bodies;
    std::vector<unsigned char> atlas;
    explicit Metro(const std::filesystem::path &path) : file(path, std::ios::binary) {
        char magic[4];
        unsigned count, ncars, bytes;
        read(magic, 4);
        read(&count, 4);
        read(&ncars, 4);
        read(&bytes, 4);
        paris = !memcmp(magic, "IKS3", 4);
        if ((!paris && memcmp(magic, "IKS1", 4)) || !count || count > 65000 || ncars > 5000 ||
            bytes > 55000000)
            throw std::runtime_error("Carte • index de la métropole invalide");
        atlas.resize(4096 * 4096 * 3);
        inflateBlock(atlas.data(), atlas.size(), bytes);
        for (auto &tree : trees) {
            unsigned nv;
            read(&nv, 4);
            if (!nv || nv > 512 || nv % 3)
                throw std::runtime_error("Carte • arbre invalide");
            tree.resize(nv);
            read(tree.data(), nv * sizeof(QuayVertex));
        }
        cars.resize(ncars);
        bodies.resize(ncars * Car::size);
        for (unsigned i = 0; i < ncars; ++i) {
            read(&cars[i], sizeof(Car));
            if (!(cars[i].period > 30 && cars[i].period < 500 &&
                  (cars[i].speed > 0 || (paris && cars[i].barge())) && std::abs(cars[i].speed) <= 15))
                throw std::runtime_error("Carte • voie invalide");
            read(bodies.data() + i * Car::size, Car::size * sizeof(QuayVertex));
        }
        blocks.resize(count);
        for (auto &s : blocks) {
            read(&s.layer, 4);
            read(&s.count, 4);
            read(&s.bytes, 4);
            read(&s.lo, 12);
            read(&s.hi, 12);
            if (s.layer > 3 || !s.count || s.count > (s.layer == 3 ? 512u : 50000u) || !s.bytes ||
                s.bytes > 4000000 || !glm::all(glm::lessThanEqual(s.lo, s.hi)))
                throw std::runtime_error("Carte • bloc invalide");
        }
        std::streamoff offset = file.tellg();
        auto checkSize = [&] {
            auto &stream = chunks.empty() ? file : chunks.back();
            stream.seekg(0, std::ios::end);
            if (!stream || stream.tellg() != offset)
                throw std::runtime_error("Carte • archive de secteurs incomplète");
        };
        // IKS3 uses whole compressed blocks in parts of at most 80 MiB.
        for (auto &s : blocks) {
            if (paris && offset + s.bytes > 80 * 1024 * 1024) {
                checkSize();
                chunks.emplace_back(path.string() + "." + std::to_string(chunks.size() + 1),
                                    std::ios::binary);
                if (!chunks.back())
                    throw std::runtime_error("Paris • partie de carte absente");
                offset = 0;
            }
            s.part = chunks.size();
            s.offset = offset;
            offset += s.bytes;
        }
        checkSize();
        if (paris) {
            std::ifstream lights(path.parent_path() / "lamps.ikl", std::ios::binary);
            unsigned n;
            if (!lights.read(magic, 4) || memcmp(magic, "IKL1", 4) ||
                !lights.read(reinterpret_cast<char *>(&n), 4) || n > 200000 || !n)
                throw std::runtime_error("Paris • inventaire des lampadaires invalide");
            lampPositions.resize(n);
            static_assert(sizeof(F) == 12);
            if (!lights.read(reinterpret_cast<char *>(lampPositions.data()), sizeof(F) * n) ||
                lights.peek() != EOF)
                throw std::runtime_error("Paris • inventaire des lampadaires incomplet");
        }
        std::cout << (paris ? "Paris" : "Perth") << " • " << count << " blocs à la demande, " << ncars
                  << " véhicules animés\n";
    }
    struct Tree {
        F pos;
        float scale, angle;
        F tint;
        float model;
    };
    static_assert(sizeof(Tree) == 36);
    std::vector<QuayVertex> load(unsigned i, std::vector<Tree> *renderTrees = nullptr) const {
        const auto &b = blocks.at(i);

        if (b.layer != 3) {
            std::vector<QuayVertex> vertices(b.count * 3);
            inflateBlock(vertices.data(), vertices.size() * sizeof(QuayVertex), b.bytes, b.offset, b.part);
            return vertices;
        }
        std::vector<Tree> instances(b.count);
        inflateBlock(instances.data(), instances.size() * sizeof(Tree), b.bytes, b.offset, b.part);
        std::vector<QuayVertex> vertices;
        vertices.reserve(216 * b.count);
        for (const auto &t : instances) {
            if (!(t.model >= 5 && t.model <= 7))
                throw std::runtime_error("Carte • essence invalide");
            float c = cosf(t.angle), s = sinf(t.angle);
            for (auto v : trees[int(t.model) - 5]) {
                v.p = t.pos + t.scale * F(c * v.p.x + s * v.p.z, v.p.y, c * v.p.z - s * v.p.x);
                float nx = v.n[0], nz = v.n[2];
                v.n[0] = clamp(c * nx + s * nz, -127.f, 127.f);
                v.n[2] = clamp(c * nz - s * nx, -127.f, 127.f);
                for (int k = 0; k < 3; ++k)
                    v.rgb[k] = clamp(t.tint[k] * v.rgb[k], 0.f, 255.f);
                vertices.push_back(v);
            }
        }
        if (renderTrees)
            *renderTrees = std::move(instances);
        return vertices;
    }
    void lower(V p, double &bottom, Surface &out) const {
        std::lock_guard lock(cacheGuard);
        focus(F(p));
        Bounds ray{F(p.x, bottom, p.z), F(p)};
        for (auto &s : nearby)
            if (blocks[s.index].overlaps(ray))
                physics(s).lower(p, bottom, out);
    }
    bool hit(const Bounds &box, V p, V inv, const Surface *floor, Surface *impact = nullptr) const {
        std::lock_guard lock(cacheGuard);
        focus(F(p));
        for (auto &s : nearby)
            if (blocks[s.index].overlaps(box) && physics(s).hit(box, p, inv, floor, impact))
                return true;
        return false;
    }
    bool carHit(V p, double seconds, double radius, V *normal = nullptr) const {
        std::lock_guard lock(cacheGuard);
        focus(F(p));
        for (unsigned i : traffic)
            if (cars[i].touches(p, seconds, radius, normal))
                return true;
        return false;
    }
};
} // namespace ik
