#pragma once
#include "rivoli.hpp"
#include "rivoli_gallery.hpp"
#include "paris_richelieu.hpp"
#include "station_trains.hpp"
#include "tuileries_path.hpp"
#include "quai_louvre.hpp"
#include "quai_petit_pont.hpp"
#include "quais_alignement.hpp"
#include "parvis_notre_dame.hpp"
#include <thread>
// Included after CollisionMesh. The core stays resident. The archive is seekable
// so a replay, a new launch site or a fast dive never depends on GPU residency.
namespace ik {
inline constexpr unsigned parisStreetFronts = 21021; // archive entries
// One generic frontage of the old Amelot building occupied two IKA1 pages.
// Remove both from the live index after reading their packet lengths, so
// drawing, shadows and contacts retain exactly the same street geometry.
inline constexpr unsigned parisLiveStreetFronts = parisStreetFronts - 2;
inline constexpr unsigned cirqueTrimFirst = 5196, lyonTrimFirst = 32342;
struct District : Bounds {
    unsigned layer, count, bytes, part = 0;
    std::streamoff offset;
    unsigned detail = 0; // Drawing radius in metres. Contacts use the full mesh.
    bool clippedGround = false;
    uint8_t overlayArea = 0; // One-based. Warm up only the districts on approach.
    uint16_t contactSlot = 0;
    float reach(float normal) const { return detail ? float(detail) : normal; }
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
    struct Motion {
        F position, axis;
        double travel;
    };
    // Offset several approaches away from the bank and split the opposite
    // routes near Debilly. These coordinates refer to IKS3, in metres.
    float riverOffset() const {
        if (center.x > 400.f && center.x < 520.f)
            return 24.f;
        if (center.x > 600.f && center.x < 700.f)
            return -50.f;
        if (center.x > 3550.f && center.x < 3700.f)
            return 14.f;
        if (center.x > 4650.f && center.x < 4750.f)
            return center.z > 600.f ? 17.f : -8.f;
        return 0.f;
    }
    static constexpr double dockClearance = 34., turnRadius = 14., turnLength = pi * turnRadius;
    double straight() const { return period - 2. * dockClearance; }
    double circuit() const { return 2. * (straight() + turnLength); }
    double station(double travel) const {
        double u = fmod(start + travel, circuit());
        return u < 0. ? u + circuit() : u;
    }
    // At most one turn in the 61 m of water behind a Paris boat. Describe
    // that bend from its incoming tangent, including across the lap seam.
    struct WakePath {
        glm::vec4 bend{};   // centre XZ, incoming heading XZ
        glm::vec4 cruise{}; // distance from turn entry, radius, speed, reserved
    };
    WakePath wakePath(double travel) const {
        const double line = straight();
        if (!barge() || line <= 0.)
            return {};
        double u = station(travel);
        if (u < line)
            u += circuit();
        const bool far = u < 2. * line + turnLength;
        const F lateral(direction.z, 0, -direction.x);
        const F pivot = center + direction * float(dockClearance + (far ? line : 0.) - start) +
                        lateral * riverOffset();
        const F axis = far ? direction : -direction;
        return {{pivot.x, pivot.z, axis.x, axis.z},
                {u - (far ? line : 2. * line + turnLength), turnRadius, -speed, 0.f}};
    }
    Motion motion(double seconds, bool paris = false) const {
        if (!barge()) {
            double progress = seconds * speed;
            // Each driver eases off at a different phase. Use the same
            // analytical odometer for the wheels, shadows and 480 Hz contacts.
            if (paris) {
                double offset = start * .82;
                progress += 1.8 * (sin(seconds * .64 + offset) - sin(offset));
            }
            return {center + direction * float(std::fmod(start + progress, period) - start), direction,
                    progress};
        }
        // Continuous cruise on two parallel legs, joined by half circles.
        // Leave room for the bow and stern throughout each turn.
        const double r = turnRadius, line = straight(), arc = turnLength;
        double progress = -seconds * speed;
        if (line <= 0.)
            return {center, direction, 0.};
        const double u = station(progress);
        double along, side, heading;
        if (u < line) {
            along = u;
            side = r;
            heading = 0.;
        } else if (u < line + arc) {
            heading = (u - line) / r;
            along = line + r * sin(heading);
            side = r * cos(heading);
        } else if (u < 2 * line + arc) {
            heading = pi;
            along = 2 * line + arc - u;
            side = -r;
        } else {
            heading = pi + (u - 2 * line - arc) / r;
            along = r * sin(heading);
            side = r * cos(heading);
        }
        const F lateral(direction.z, 0, -direction.x);
        return {center + direction * float(dockClearance + along - start) + lateral * float(side + riverOffset()),
                direction * float(cos(heading)) - lateral * float(sin(heading)), progress};
    }
    F shift(double seconds, bool paris = false) const { return motion(seconds, paris).position - center; }
    bool touches(V p, double seconds, double radius, V *normal = nullptr, bool paris = false) const {
        return touchesPose(p, radius, normal, motion(seconds, paris), barge(), false);
    }
    static bool touchesPose(V p, double radius, V *normal, const Motion &pose, bool boat, bool tall,
                            double vertical = -1., double *depth = nullptr, bool deuche = false) {
        V delta = p - V(pose.position);
        const F dir = pose.axis;
        double along = delta.x * dir.x + delta.z * dir.z;
        double across = delta.z * dir.x - delta.x * dir.z;
        double halfLength = boat ? 11.5 : deuche ? 1.92 : 2.24, halfWidth = boat ? 2.48 : deuche ? .75 : .99;
        if (!(abs(along) < halfLength + radius && abs(across) < halfWidth + radius))
            return false;
        double top = boat ? (along < -4.8 && along > -9.3 ? 3.46 : 2.18) : tall ? 1.15 : deuche ? .81 : .79;
        double bottom = boat ? -.1 : -.79;
        double y = boat ? delta.y : delta.y - along * dir.y;
        if (vertical < 0.)
            vertical = radius;
        if (!(y < top + vertical && y > bottom - vertical))
            return false;
        if (normal) {
            // Closest face of the existing box, including the road gradient.
            double dx = halfLength + radius - abs(along), dz = halfWidth + radius - abs(across);
            V axis(dir.x, 0, dir.z);
            double dy = min(top - y, y - bottom) + vertical;
            if (depth)
                *depth = min({dx, dy, dz});
            if (dy < min(dx, dz)) {
                V n = boat ? up : glm::normalize(up - double(dir.y) * axis);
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
    // At the NW corner of the Arc, IGN class 2 returns include a second
    // level below the paving. Fit only the upper surface of the two patches
    // in the original IKS3 tile, before collision, lighting or either upload.
    // The ramps and the separate cycling tunnel mesh must stay untouched.
    static void gradeEtoile(std::span<QuayVertex> vertices) {
        if (vertices.size() != 702 * 3 ||
            crc32(0, reinterpret_cast<const Bytef *>(vertices.data()), vertices.size_bytes()) != 0xd2678746u)
            return;
        for (size_t i = 0; i < vertices.size(); i += 3) {
            auto face = vertices.subspan(i, 3);
            bool graded = false;
            for (auto &v : face) {
                float x = v.p.x, z = v.p.z;
                F normal;
                if (x >= 362 && x <= 382 && z >= -1916 && z <= -1898) {
                    x -= 372;
                    z += 1907;
                    v.p.y = 31.61652f + .01607f * x + .00519f * z +
                            .0004614f * x * z - .0002095f * x * x - .0005965f * z * z;
                    normal = {-.01607f - .0004614f * z + .000419f * x, 1.f,
                              -.00519f - .0004614f * x + .001193f * z};
                } else if (x >= 352 && x <= 360 && z >= -1890 && z <= -1880) {
                    v.p.y = 31.50635f + .0176f * (x - 356) + .00675f * (z + 1886);
                    normal = {-.0176f, 1.f, -.00675f};
                } else
                    continue;
                normal = glm::normalize(normal) * 127.f;
                for (int j = 0; j < 3; ++j)
                    v.n[j] = int8_t(std::lround(normal[j]));
                graded = true;
            }
            // The steep triangles of the old pit used the quay-wall material,
            // which would still reject a landing even after lifting the ground.
            if (graded)
                for (auto &v : face)
                    v.id = 5;
        }
    }

    // In the existing IKS3 archive some party walls inherit the height of
    // a low courtyard eave. Trim only transverse gables in the open Meurice
    // passage. Apply before building either the BVH or a GPU batch.
    static void trimGallery(std::vector<QuayVertex> &vertices) {
        constexpr float soffit = 13.05556f; // 1 cm inside the solid ceiling
        size_t out = 0;
        for (size_t i = 0; i < vertices.size(); i += 3) {
            auto *face = vertices.data() + i;
            if ((face->id == 15 || face->id == 27) &&
                std::abs(face->n[0] * Rivoli::axis.x + face->n[2] * Rivoli::axis.z) > 125.) {
                bool inside = true, crosses = false;
                for (int j = 0; j < 3; ++j) {
                    V p(face[j].p);
                    double along = Rivoli::distance(p);
                    double across = glm::dot(p - Rivoli::origin, Rivoli::side);
                    // The last panel can extend behind the shopfront. Only
                    // trim walls with an actual vertex in the open passage.
                    inside &= along > 0. && along < 144. && across > -2.5 && across < 5.8 && p.y > 10.;
                    crosses |= across < 1.5;
                }
                if (inside && crosses) {
                    float top = std::max({face[0].p.y, face[1].p.y, face[2].p.y});
                    if (top < soffit + .001f)
                        continue; // inverted apron entirely below the ceiling
                    for (int j = 0; j < 3; ++j)
                        face[j].p.y = std::max(soffit, face[j].p.y);
                }
            }
            if (out != i)
                std::copy_n(face, 3, vertices.data() + out);
            out += 3;
        }
        vertices.resize(out);
    }
    rivoli_gallery::Galleries galleries;
    std::vector<QuayVertex> ienaAprons, louvreApron;
    unsigned ienaBlock = ~0u;
    // Rendering (including the camera probe) and the 480 Hz flight thread
    // share the block index. Only the short seek/read pair holds the file lock.
    mutable std::mutex cacheGuard, fileGuard;
    mutable std::ifstream file;
    mutable std::vector<std::ifstream> chunks;
    // The architecture layer uses the same compressed triangles as IKS3.
    // Append it after repairing the gallery, so trim/cap detection only
    // sees the original walls. Both renderers and the BVH share these IDs.
    void architecture(const std::filesystem::path &path, unsigned maxPages = 4096) {
        auto &stream = chunks.emplace_back(path, std::ios::binary);
        auto readField = [&](auto &field) {
            if (!stream.read(reinterpret_cast<char *>(&field), sizeof(field)))
                throw std::runtime_error("Paris • archive de relief absente ou tronquée");
        };
        char magic[4];
        unsigned count;
        readField(magic);
        readField(count);
        if (memcmp(magic, "IKA1", 4) || !count || count > maxPages)
            throw std::runtime_error("Paris • index de relief invalide");
        blocks.reserve(blocks.size() + count);
        const bool streetTrim = path.filename() == "modenatures.ikd" && count == 50 + 2 * parisStreetFronts;
        std::streamoff offset = 8 + 36 * count;
        for (unsigned i = 0; i < count; ++i) {
            auto &b = blocks.emplace_back();
            readField(b.detail);
            readField(b.count);
            readField(b.bytes);
            readField(b.lo);
            readField(b.hi);
            if (b.detail < 32 || b.detail > 300 || !b.count || b.count > 7000 || !b.bytes ||
                b.bytes > 512 * 1024 || !glm::all(glm::lessThanEqual(b.lo, b.hi)) ||
                !glm::all(glm::greaterThanEqual(b.lo, F(-8192))) ||
                !glm::all(glm::lessThanEqual(b.hi, F(8192))))
                throw std::runtime_error("Paris • secteur de relief invalide");
            b.layer = 2;
            b.part = chunks.size();
            b.offset = offset;
            offset += b.bytes;
            if (streetTrim && (i == cirqueTrimFirst || i == cirqueTrimFirst + 1)) {
                if (b.count != (i == cirqueTrimFirst ? 432u : 540u) || b.lo.x < 5675.f || b.hi.x > 5678.f ||
                    b.lo.z < -677.f || b.hi.z > -668.f)
                    throw std::runtime_error("Paris • encadrement du cirque incompatible");
                blocks.pop_back();
            } else if (streetTrim && (i == lyonTrimFirst || i == lyonTrimFirst + 1)) {
                if (b.count != (i == lyonTrimFirst ? 432u : 588u) || b.lo.x < 6124.f || b.hi.x > 6131.f ||
                    b.lo.z < 1336.f || b.hi.z > 1344.f)
                    throw std::runtime_error("Paris • encadrement du parvis de Lyon incompatible");
                blocks.pop_back();
            }
        }
        stream.seekg(0, std::ios::end);
        if (!stream || stream.tellg() != offset)
            throw std::runtime_error("Paris • taille du relief incohérente");
    }
    // IKH1 replaces a few complete sectors, including the terrain under the
    // patio. Keep stable IDs for the rest of IKS3/IKA1. All consumers (also
    // shadows, offline lighting, picking and collision) see the same index.
    static constexpr std::array<const char *, 160> districtFiles{
        "halles.ikh", "beaubourg.ikh", "tuileries.ikh", "chatelet.ikh", "chapelle.ikh",
        "republique.ikh", "bourse.ikh", "michel.ikh", "auxerrois.ikh", "royal.ikh", "luxembourg.ikh",
        "antin.ikh", "gervais.ikh", "sulpice.ikh", "bourgogne.ikh", "germain.ikh",
        "grace.ikh", "sorbonne.ikh", "etienne.ikh", "arenes.ikh", "samaritaine.ikh",
        "orangerie.ikh", "chevet.ikh", "louis.ikh", "trinite.ikh", "vincent.ikh",
        "lorette.ikh", "roch.ikh", "prieure.ikh", "nicolas.ikh", "laurent.ikh",
        "rouge.ikh", "galette.ikh", "tertre.ikh", "nord.ikh", "est.ikh",
        "lazare.ikh", "montpar.ikh", "auster.ikh", "lafayette.ikh", "brongniart.ikh",
        "branly.ikh", "canal.ikh", "observatoire.ikh", "jussieu.ikh", "plantes.ikh",
        "vosges.ikh", "monceau.ikh", "batignolles.ikh", "champ.ikh", "temple.ikh",
        "beaugrenelle.ikh", "expo.ikh", "rex.ikh", "ima.ikh", "maillot.ikh",
        "maine.ikh", "arts.ikh", "denis.ikh", "martin.ikh", "quadrige.ikh",
        "vendome.ikh", "dauphine.ikh", "augustin.ikh", "bastille.ikh", "bourbon.ikh",
        "chaillot.ikh", "horloge.ikh", "hotel.ikh", "invalides.ikh", "napoleon.ikh",
        "alexandre.ikh", "sacre.ikh", "concorde.ikh", "faubourg.ikh", "nation.ikh", "arsenal.ikh",
        "vincennes.ikh", "toits.ikh", "sommets.ikh", "montmartre.ikh", "ponts.ikh",
        "champs.ikh", "guichets.ikh", "navarre.ikh", "hallespie.ikh", "maraissud.ikh",
        "maraisrues.ikh", "maraisnord.ikh", "sens.ikh", "miron.ikh", "morland.ikh",
        "village.ikh", "asnier.ikh", "passages.ikh", "megisserie.ikh", "charlemagne.ikh", "forum.ikh",
        "bassins.ikh", "canaldetail.ikh", "montorgueil.ikh", "galeries.ikh", "boulevards.ikh", "vivienne.ikh",
        "brady.ikh", "courroyale.ikh", "saintefoy.ikh", "templecour.ikh",
        "gares.ikh", "quais.ikh", "sentier.ikh", "marais.ikh",
        "caire.ikh", "portlouvre.ikh", "parvis.ikh", "follereau.ikh",
        "centrepieton.ikh", "berges.ikh", "sentierbis.ikh", "garesnouveau.ikh",
        "vero.ikh", "prado.ikh", "saint.ikh", "vincentbis.ikh",
        "louvrebis.ikh", "innocentsbis.ikh", "verdunbis.ikh", "neuf.ikh", "cinq.ikh", "sept.ikh", "ruesfin.ikh", "faisceaux.ikh",
        "tunnelrive.ikh", "traversees.ikh", "porches.ikh", "patrimoine.ikh", "galeriefpv.ikh",
        "belleville.ikh", "lointain.ikh", "ambroise.ikh", "blum.ikh", "spectacles.ikh", "oberkampf.ikh", "voltaire.ikh",
        "lyon.ikh", "bercy.ikh", "aligre.ikh", "daumesnil.ikh", "reuilly.ikh",
        "croix.ikh", "gambetta.ikh", "lachaise.ikh", "menilmontant.ikh",
        "joffrin.ikh", "clignancourt.ikh", "poteau.ikh", "cloys.ikh", "ornano.ikh", "ligne2.ikh", "aiguilles.ikh"};
    static constexpr unsigned districts = districtFiles.size();
    void overlay(const std::filesystem::path &path, unsigned area) {
        auto &stream = chunks.emplace_back(path, std::ios::binary);
        auto readField = [&](auto &field) {
            if (!stream.read(reinterpret_cast<char *>(&field), sizeof(field)))
                throw std::runtime_error("Paris • reconstruction du quartier absente ou tronquée");
        };
        char magic[4];
        unsigned base, count;
        readField(magic);
        readField(base);
        readField(count);
        if (memcmp(magic, "IKH1", 4) || base != blocks.size() || !count || count > 2048)
            throw std::runtime_error("Paris • index du quartier incompatible");
        std::streamoff at = 12 + count * 52;
        localContacts[area] = std::make_unique<ContactSlot[]>(count);
        // A 2 km strip is streamed by proximity. Do not warm its distant
        // housing blocks as if they were one small monument.
        const bool skyline = path.filename() == "vincennes.ikh";
        const bool roofs = path.filename() == "toits.ikh";
        const bool background = path.filename() == "lointain.ikh";
        const bool expansion = background || path.filename() == "belleville.ikh";
        const bool scattered = path.filename() == "aiguilles.ikh" || path.filename() == "ligne2.ikh" || path.filename() == "ornano.ikh" || path.filename() == "joffrin.ikh" || path.filename() == "clignancourt.ikh" ||
                               path.filename() == "poteau.ikh" || path.filename() == "cloys.ikh" ||
                               path.filename() == "croix.ikh" || path.filename() == "gambetta.ikh" ||
                               path.filename() == "lachaise.ikh" || path.filename() == "menilmontant.ikh" ||
                               path.filename() == "lyon.ikh" || path.filename() == "bercy.ikh" ||
                               path.filename() == "aligre.ikh" || path.filename() == "daumesnil.ikh" ||
                               path.filename() == "reuilly.ikh" ||
                               path.filename() == "oberkampf.ikh" || path.filename() == "voltaire.ikh" ||
                               path.filename() == "ambroise.ikh" || path.filename() == "blum.ikh" ||
                               path.filename() == "spectacles.ikh" || expansion || path.filename() == "faubourg.ikh" || path.filename() == "sommets.ikh" ||
                               path.filename() == "montmartre.ikh" || path.filename() == "ponts.ikh" ||
                               path.filename() == "champs.ikh" || path.filename() == "navarre.ikh" ||
                               path.filename() == "hallespie.ikh" || path.filename() == "maraissud.ikh" ||
                               path.filename() == "maraisrues.ikh" || path.filename() == "maraisnord.ikh" ||
                               path.filename() == "sens.ikh" || path.filename() == "miron.ikh" ||
                               path.filename() == "morland.ikh" || path.filename() == "village.ikh" ||
                               path.filename() == "asnier.ikh" || path.filename() == "passages.ikh" ||
                               path.filename() == "megisserie.ikh" || path.filename() == "charlemagne.ikh" ||
                               path.filename() == "forum.ikh" || path.filename() == "bassins.ikh" ||
                               path.filename() == "canaldetail.ikh" || path.filename() == "montorgueil.ikh" ||
                               path.filename() == "galeries.ikh" || path.filename() == "boulevards.ikh" ||
                               path.filename() == "vivienne.ikh" || path.filename() == "brady.ikh" ||
                               path.filename() == "courroyale.ikh" || path.filename() == "saintefoy.ikh" ||
                               path.filename() == "templecour.ikh" || path.filename() == "gares.ikh" ||
                               path.filename() == "quais.ikh" || path.filename() == "sentier.ikh" ||
                               path.filename() == "marais.ikh" || path.filename() == "caire.ikh" ||
                               path.filename() == "portlouvre.ikh" || path.filename() == "parvis.ikh" ||
                               path.filename() == "follereau.ikh" ||
                               path.filename() == "centrepieton.ikh" || path.filename() == "berges.ikh" ||
                               path.filename() == "sentierbis.ikh" || path.filename() == "garesnouveau.ikh" ||
                               path.filename() == "vero.ikh" || path.filename() == "prado.ikh" ||
                               path.filename() == "saint.ikh" || path.filename() == "vincentbis.ikh" ||
                               path.filename() == "louvrebis.ikh" || path.filename() == "innocentsbis.ikh" ||
                               path.filename() == "verdunbis.ikh" || path.filename() == "neuf.ikh" ||
                               path.filename() == "cinq.ikh" || path.filename() == "sept.ikh" ||
                               path.filename() == "ruesfin.ikh" || path.filename() == "faisceaux.ikh" ||
                               path.filename() == "traversees.ikh" || path.filename() == "porches.ikh" ||
                               path.filename() == "patrimoine.ikh";
        // A scattered overlay can span kilometres. Warm only its expensive
        // ground tiles, never its distant buildings or trees. The first
        // overlap triggers the existing worker, and the exact same BVH is
        // still built synchronously if the aircraft reaches a tile first.
        unsigned remaining = skyline || roofs || background ? 0u : scattered ? 48000u : 220000u;
        unsigned previous = 0;
        for (unsigned r = 0; r < count; ++r) {
            unsigned id, oldCount, oldBytes;
            readField(id);
            readField(oldCount);
            readField(oldBytes);
            unsigned kind;
            readField(kind);
            // A second cut of a dry ground tile must explicitly match the
            // immediately preceding surface, including its 128 m footprint.
            const bool recut = kind == 256;
            // A building may be split across an earlier district boundary.
            // Match both prior payloads before replacing the entire building.
            const bool rebuild = kind == 257;
            // Roof-mounted stacks and balconies follow their supporting
            // walls. Their draw distance must survive the final replacement.
            // Ourscamp shares only these original accessory blocks with Miron.
            const bool asnier = kind == 258 && path.filename() == "asnier.ikh" &&
                                (id == 7409 || id == 21218 || id == 24804 || id == 28389 || id == 31974);
            // Both decoration levels of the Dussoubs café follow the moved terrace.
            const bool cafe = path.filename() == "galeries.ikh" && (id == 53115 || id == 53242);
            // Enamel backing and lettering of the same Rue Saint-Marc plaque.
            const bool plaque = path.filename() == "boulevards.ikh" && (id == 52994 || id == 53124);
            // The existing Palais-Royal arcade trim follows its rebuilt piers.
            const bool arcade = path.filename() == "courroyale.ikh" &&
                                ((id >= 49581 && id <= 49584) || (id >= 49590 && id <= 49593));
            // The two transverse openings inside the Passage des Panoramas.
            const bool panos = path.filename() == "sentier.ikh" && (id == 53387 || id == 53390);
            // Parapets at the three Halles landings and iron feet under the Pont des Arts.
            const bool parvis = path.filename() == "parvis.ikh" &&
                                id < blocks.size() && blocks[id].overlayArea &&
                                std::string_view(districtFiles[blocks[id].overlayArea - 1]) == "halles.ikh" &&
                                (id == 49244 || id == 49245 || id == 49247 || id == 49248 ||
                                 (id >= 49252 && id <= 49256));
            const bool arts = path.filename() == "portlouvre.ikh" && id == 50131 && id < blocks.size() &&
                              blocks[id].overlayArea && std::string_view(districtFiles[blocks[id].overlayArea - 1]) == "arts.ikh";
            const bool perron = path.filename() == "vero.ikh" && (id == 53616 || id == 53626) &&
                                id < blocks.size() && blocks[id].overlayArea &&
                                std::string_view(districtFiles[blocks[id].overlayArea - 1]) == "courroyale.ikh";
            const bool trim = kind == 258 &&
                              (roofs || path.filename() == "maraissud.ikh" || asnier || cafe || plaque || arcade || panos || parvis || arts || perron);
            const bool shared = id < blocks.size() && blocks[id].overlayArea;
            // Re-anchor only the named tree packets. The preceding district, count
            // and packed length must still match the old archive.
            constexpr unsigned promenade[]{51106, 51107, 51127, 51128, 51146, 51147, 51167, 51168, 51184, 51185,
                                           51205, 51206, 51226, 51227, 51247, 51248};
            const auto priorArea = shared ? std::string_view(districtFiles[blocks[id].overlayArea - 1]) : std::string_view{};
            const bool grove = shared && kind == 3 && blocks[id].layer == 3 &&
                               ((id == 40802 && path.filename() == "patrimoine.ikh" && priorArea == "sacre.ikh") ||
                                (id == 51315 && path.filename() == "lachaise.ikh" && priorArea == "faubourg.ikh") ||
                                (path.filename() == "aligre.ikh" && priorArea == "faubourg.ikh" &&
                                 std::find(std::begin(promenade), std::end(promenade), id) != std::end(promenade)));
            if ((r && id <= previous) || id > blocks.size() || (recut || rebuild || trim || grove) != shared ||
                (roofs && !(rebuild || trim)) ||
                (recut && !blocks[id].clippedGround) ||
                (rebuild && blocks[id].layer != 1) || (trim && blocks[id].layer != 2) ||
                (id == blocks.size() ? oldCount || oldBytes
                                     : oldCount != blocks[id].count || oldBytes != blocks[id].bytes ||
                                           galleries.corrected.count(id)))
                throw std::runtime_error("Paris • secteur du quartier incompatible avec la carte");
            previous = id;
            auto &b = id == blocks.size() ? blocks.emplace_back() : blocks[id];
            const auto priorLo = recut ? b.lo : F(0), priorHi = recut ? b.hi : F(0);
            const auto priorDetail = b.detail;
            const bool east = skyline || (roofs && b.lo.x >= 8192);
            const F lower = expansion ? F(6100, -8192, -4096) : east ? F(8192, -8192, -8192) : F(-8192);
            // The Reuilly frontage group straddles the east tile boundary.
            const bool reuilly = path.filename() == "daumesnil.ikh" || path.filename() == "reuilly.ikh";
            const F upper = expansion ? F(10240, 8192, 4096) : east ? F(10240, 8192, 8192) :
                            path.filename() == "menilmontant.ikh" ? F(8400, 8192, 8192) : reuilly ? F(8256, 8192, 8192) : F(8192);
            b.layer = trim ? 2 : rebuild ? 1 : recut ? 0 : kind;
            readField(b.detail);
            if ((roofs || trim) && b.detail != priorDetail)
                throw std::runtime_error("Paris • portée d’une toiture incompatible");
            readField(b.count);
            readField(b.bytes);
            readField(b.lo);
            readField(b.hi);
            // River tiles may inherit the unchanged bed only from their known predecessor.
            const std::string_view owner = b.overlayArea ? districtFiles[b.overlayArea - 1] : "";
            const bool bridgeTile = recut && b.lo == priorLo && b.hi == priorHi &&
                ((id == 1830 && path.filename() == "galeriefpv.ikh" && owner == "tunnelrive.ikh") ||
                 (id == 2093 && path.filename() == "traversees.ikh" && owner == "saint.ikh") ||
                 (id == 1830 && path.filename() == "tunnelrive.ikh" && owner == "quais.ikh") ||
                 (path.filename() == "ruesfin.ikh" &&
                  ((id == 1895 && owner == "louvrebis.ikh") ||
                   (id == 2419 && owner == "ponts.ikh") ||
                   (owner == "cinq.ikh" && (id == 2289 || id == 2353 || id == 2421 ||
                                           id == 2484 || id == 2551 || id == 2615)) ||
                   ((id == 1959 || id == 2000) && owner == "sept.ikh"))) ||
                 (id == 2032 && path.filename() == "hallespie.ikh" && owner == "ponts.ikh") ||
                 (path.filename() == "louvrebis.ikh" &&
                  ((id == 1963 && owner == "portlouvre.ikh") ||
                   ((id == 1895 || id == 1896) && owner == "berges.ikh"))) ||
                 (id == 2032 && path.filename() == "innocentsbis.ikh" && owner == "hallespie.ikh") ||
                 (id == 1963 && path.filename() == "portlouvre.ikh" && owner == "quais.ikh") ||
                 (path.filename() == "berges.ikh" &&
                  (((id == 1698 || id == 1764 || id == 1896 || id == 1897) && owner == "quais.ikh") ||
                   ((id == 1831 || id == 1895) && owner == "portlouvre.ikh"))) ||
                 (path.filename() == "saint.ikh" && owner == "dauphine.ikh" && (id == 2093 || id == 2094)) ||
                 (path.filename() == "quais.ikh" &&
                  ((id == 1764 && owner == "ponts.ikh") ||
                   ((id == 1896 || id == 1897) && owner == "guichets.ikh"))));
            if (recut && (b.lo.x != priorLo.x || b.lo.z != priorLo.z || b.hi.x != priorHi.x ||
                          b.hi.z != priorHi.z || (b.lo.y <= .01f && !bridgeTile)))
                throw std::runtime_error("Paris • emprise de sol discontinue");
            if (b.layer > 3 || !b.count || b.count > (b.layer == 3 ? 512u : 50000u) ||
                !b.bytes || b.bytes > 4000000 ||
                (b.detail && (b.layer != 2 || b.detail < 32 || b.detail > 300 || b.count > 7000)) ||
                !glm::all(glm::lessThanEqual(b.lo, b.hi)) ||
                !glm::all(glm::greaterThanEqual(b.lo, lower)) ||
                !glm::all(glm::lessThanEqual(b.hi, upper)) ||
                ((skyline || expansion) && (oldCount || oldBytes || b.detail || b.layer == 2)))
                throw std::runtime_error("Paris • géométrie du quartier invalide " + path.filename().string() + " #" + std::to_string(id));
            b.part = chunks.size();
            b.offset = at;
            b.clippedGround = b.layer == 0;
            // Keep each district's local collision cache. A change to one
            // cornice never starts loading roofs on the far side of the city.
            if (roofs) {
                at += b.bytes;
                continue;
            }
            if (b.layer == 1 || b.layer == 2)
                rail::expandStationBounds(b, districtFiles[area]);
            b.overlayArea = uint8_t(area + 1);
            b.contactSlot = 0;
            // The archive reader caps a tree prototype at 512 vertices.
            const unsigned faces = b.layer == 3 ? b.count * (512 / 3) : b.count;
            if (faces <= remaining && (!scattered || (b.layer == 0 && faces >= 3000))) {
                remaining -= faces;
                localContacts[area][contactCount[area]].index = id;
                b.contactSlot = uint16_t(++contactCount[area]);
            }
            at += b.bytes;
        }
        stream.seekg(0, std::ios::end);
        if (!stream || stream.tellg() != at)
            throw std::runtime_error("Paris • taille du quartier incohérente");
    }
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
        // Scoped to one immutable block and accessed only under cacheGuard.
        CollisionMesh::Neighborhood near{};
    };
    mutable std::vector<Local> nearby;
    mutable std::vector<unsigned> traffic;
    mutable F anchor{1e8f};
    struct ContactSlot {
        unsigned index = 0;
        std::once_flag ready;
        std::unique_ptr<CollisionMesh> mesh;
    };
    std::array<std::unique_ptr<ContactSlot[]>, districts> localContacts;
    std::array<unsigned, districts> contactCount{};
    std::unique_ptr<CollisionMesh> buildContacts(unsigned id) const {
        auto mesh = std::make_unique<CollisionMesh>();
        mesh->vertices = load(id);
        mesh->buildIndex();
        return mesh;
    }
    const CollisionMesh &prepared(ContactSlot &slot) const {
        std::call_once(slot.ready, [&] { slot.mesh = buildContacts(slot.index); });
        return *slot.mesh;
    }
    // Called under cacheGuard once a patched block enters the nearby set.
    // The worker never takes cacheGuard. A query arriving first still builds
    // the exact mesh on demand. Retain the immutable index across U-turns.
    void anticipateContacts(unsigned area) const {
        if (preparationStarted[area])
            return;
        preparationStarted[area] = true;
        try {
            preparation[area] = std::jthread([this, area](std::stop_token stop) {
                for (unsigned i = 0; i < contactCount[area] && !stop.stop_requested(); ++i)
                    try {
                        const auto &slot = localContacts[area][i];
                        if (blocks[slot.index].overlayArea == area + 1)
                            prepared(localContacts[area][i]);
                    } catch (const std::exception &) {
                        // Leave the slot uninitialised. A real contact query
                        // retries the load and reports the error to the caller.
                        break;
                    }
            });
        } catch (const std::system_error &) {
            // Thread quota exhausted. Synchronous queries remain available.
        }
    }
    // Keep an overlap on every side of the active cell. Use actual triangle
    // bounds, never the block's centre, for roofs crossing a seam.
    bool focus(F p) const {
        if (glm::all(glm::lessThan(glm::abs(p - anchor), F(48.f))))
            return false;
        const bool jump = glm::any(glm::greaterThan(glm::abs(p - anchor), F(176.f)));
        anchor = p;
        std::vector<Local> next;
        // Both windows are ordered by block ID. Reuse prepared contacts
        // with a linear merge even along densely decorated streets.
        next.reserve(nearby.size());
        auto old = nearby.begin();
        Bounds box{p - F(88, 2000, 88), p + F(88, 2000, 88)};
        for (unsigned i = 0; i < blocks.size(); ++i) {
            if (!blocks[i].overlaps(box))
                continue;
            if (blocks[i].contactSlot)
                anticipateContacts(blocks[i].overlayArea - 1);
            Local slot{i, nullptr};
            while (old != nearby.end() && old->index < i)
                ++old;
            if (old != nearby.end() && old->index == i)
                slot.mesh = std::move(old++->mesh);
            next.push_back(std::move(slot));
        }
        nearby.swap(next);
        traffic.clear();
        for (unsigned i = 0; i < cars.size(); ++i) {
            const auto &c = cars[i];
            if (horiz(V(c.center - p)) < c.period + 100.)
                traffic.push_back(i);
        }
        return jump;
    }
    // A long camera cut can invalidate every mesh under the rotors at once.
    // Decode the exact blocks that lower() must visit. The ordered triangle
    // queries still run on the calling thread under cacheGuard.
    void prepareJump(const Bounds &ray) const {
        std::vector<Local *> pending;
        for (auto &s : nearby)
            if (blocks[s.index].overlaps(ray))
                pending.push_back(&s);
        if (pending.size() < 4)
            return;
        const unsigned n = std::min(3u, map_startup::lanes());
        auto load = [&](unsigned lane) {
            for (size_t j = lane; j < pending.size(); j += n)
                physics(*pending[j]);
        };
        map_startup::Task one(n > 1, [&] { if (n > 1) load(1); });
        map_startup::Task two(n > 2, [&] { if (n > 2) load(2); });
        load(0);
        one.wait();
        two.wait();
    }
    const CollisionMesh &physics(Local &s) const {
        if (auto slot = blocks[s.index].contactSlot)
            return prepared(localContacts[blocks[s.index].overlayArea - 1][slot - 1]);
        if (!s.mesh)
            s.mesh = buildContacts(s.index);
        return *s.mesh;
    }

  public:
    bool paris = false;
    // A small generated district shares the same spatial bounds, streaming
    // and contact generation as the packaged masonry. Append only after
    // reading all overlays, whose indices must remain stable.
    void addIenaAprons(std::vector<QuayVertex> mesh) {
        ienaBlock = unsigned(blocks.size());
        auto &b = blocks.emplace_back();
        b.layer = 1;
        b.count = unsigned(mesh.size() / 3);
        for (const auto &v : mesh)
            b.add(v.p);
        ienaAprons = std::move(mesh);
    }
    const auto &rivoliGalleries() const { return galleries; }
    // The Clignancourt extension streams its ground as layer 1 alongside
    // buildings. Only aligned full tiles from the terrain survey qualify.
    static bool northGround(const District &b) {
        return b.layer == 1 && !b.detail && b.overlayArea && b.overlayArea <= districtFiles.size() &&
               std::string_view(districtFiles[b.overlayArea - 1]) == "cloys.ikh" &&
               b.lo.x >= 1536 && b.hi.x <= 6144 && b.lo.z >= -4864 && b.hi.z <= -4096 &&
               b.hi.x - b.lo.x == 128 && b.hi.z - b.lo.z == 128 &&
               std::fmod(b.lo.x, 128.f) == 0.f && std::fmod(b.lo.z, 128.f) == 0.f;
    }
    static bool arcade(const District &block) {
        if (!block.overlayArea)
            return false;
        const std::string_view owner = districtFiles[block.overlayArea - 1];
        return owner == "galeries.ikh" || owner == "boulevards.ikh" || owner == "vivienne.ikh" ||
               owner == "brady.ikh" || owner == "templecour.ikh" || owner == "caire.ikh" ||
               owner == "vero.ikh" || owner == "prado.ikh";
    }
    const auto &treeModels() const { return trees; }
    std::vector<District> blocks;
    std::vector<Car> cars;
    std::vector<F> lampPositions;
    std::vector<unsigned char> atlas;

  private:
    // Declared last so the worker joins before its input data is destroyed.
    mutable std::array<bool, districts> preparationStarted{};
    mutable std::array<std::jthread, districts> preparation;

  public:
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
        for (unsigned i = 0; i < ncars; ++i) {
            read(&cars[i], sizeof(Car));
            if (!(cars[i].period > 30 && cars[i].period < 500 &&
                  (cars[i].speed > 0 || (paris && cars[i].barge())) && std::abs(cars[i].speed) <= 15))
                throw std::runtime_error("Carte • voie invalide");
            // The archive also contains a baked mesh for each old straight
            // lane. Rendering uses shared instanced models, including OpenGL.
            file.seekg(Car::size * sizeof(QuayVertex), std::ios::cur);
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
            // The archive index is complete. Resolve the street corners
            // once across block boundaries, before CPU/GPU work diverges.
            rivoli_gallery::Blocks strip;
            for (unsigned i = 0; i < blocks.size(); ++i)
                if (blocks[i].layer == 1 && rivoli_gallery::candidate(blocks[i]))
                    strip.emplace(i, load(i));
            galleries.prepare(std::move(strip));
            // These blocks now come from the repaired mesh. Keep allocation
            // estimates in sync even when clipping adds a few triangles.
            for (const auto &[id, section] : galleries.corrected)
                blocks[id].count = unsigned(section.size() / 3);
            architecture(path.parent_path() / "relief.ikd");
            for (unsigned area = 0; area < districts; ++area)
                overlay(path.parent_path() / districtFiles[area], area);
            // Appended last to keep all IKS3, IKA1 and IKH1 block IDs stable.
            // These are solid ledges, shutters and rails. Both renderers and
            // the collision reader see exactly the same geometry.
            // Only the trim index grows. Each of the street fronts
            // has two independently streamed pages after the original 50.
            architecture(path.parent_path() / "modenatures.ikd", 50 + 2 * parisStreetFronts);
            // Cache the dressed face once for both the contact mesh and drawing.
            // Retain every archive index and update the allocation bound.
            if (blocks.size()>1964 && blocks[1964].count==3107 && !blocks[1964].layer) {
                auto source=load(1964);
                if (quai_louvre::fit(1964,source)) {
                    louvreApron=quai_louvre::plinth(source);
                    auto &wall=blocks[1964];
                    wall.count=unsigned(louvreApron.size()/3);
                    for (const auto &v:louvreApron) wall.add(v.p);
                }
            }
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
        std::cout << (paris ? "Paris" : "Perth") << " • " << blocks.size() << " blocs à la demande, " << ncars
                  << " enregistrements de voies\n";
    }
    struct Tree {
        F pos;
        float scale, angle;
        F tint;
        float model;
    };
    static_assert(sizeof(Tree) == 36);
    // Let GPU instancing read the exact same placements without expanding
    // hundreds of vertices per tree. CPU contacts still use load() below.
    std::vector<Tree> treeInstances(unsigned i) const {
        const auto &b = blocks.at(i);
        if (b.layer != 3)
            throw std::invalid_argument("Carte • bloc sans arbres");
        std::vector<Tree> instances(b.count);
        inflateBlock(instances.data(), instances.size() * sizeof(Tree), b.bytes, b.offset, b.part);
        for (const auto &t : instances)
            if (!(t.model >= 5 && t.model <= 7))
                throw std::runtime_error("Carte • essence invalide");
        // Eiffel-side towpath, west of Iéna. Three survey points were
        // on the retaining slope. The adjacent shelf has < 3° of grade,
        // clear of the pedestrian circuit. Both draw paths and the contact
        // mesh use these exact ground intersections.
        if (paris && i == 39627 && instances.size() == 37 &&
            crc32(0, reinterpret_cast<const Bytef *>(instances.data()), 37 * sizeof(Tree)) == 0x2bee77f7u)
            instances[35].pos = F(99.01250f, 2.558787f, -159.344f);
        if (paris && i == 42883 && instances.size() == 10 &&
            crc32(0, reinterpret_cast<const Bytef *>(instances.data()), 10 * sizeof(Tree)) == 0xf5b09e5au) {
            instances[5].pos = F(91.625f, 2.532495f, -151.660f);
            instances[6].pos = F(79.01250f, 2.558152f, -137.344f);
        }
        // Petit-Pont. Continue the two rows on the level bank, away from
        // the retaining wall (IKS3 terrain blocks 2224 and 2288). Check
        // each unmodified block before moving the roots. OpenGL, Vulkan
        // and contact expansion all consume this placement.
        if (paris && i == 38856 && instances.size() == 16 &&
            crc32(0, reinterpret_cast<const Bytef *>(instances.data()), 16 * sizeof(Tree)) == 0x3caa5ebdu)
            instances[15].pos = F(4112.9f, 8.24593f, 361.4f);
        if (paris && i == 41369 && instances.size() == 9 &&
            crc32(0, reinterpret_cast<const Bytef *>(instances.data()), 9 * sizeof(Tree)) == 0x8cdd8b98u) {
            instances[0].pos = F(instances[0].pos.x, 9.02227f, 420.4f);
            instances[5].pos = F(instances[5].pos.x, 9.27825f, 421.8f);
            instances[8].pos = F(4163.1f, 8.67257f, 389.5f);
        }
        // Some trees were planted below the upper quay. Keep even the
        // deepest trunk flare (0.43 times the instance scale) above the
        // slab. Use the same placement in both renderers and for contacts.
        if (paris && b.hi.x > 2900.f && b.lo.x < 3690.f) {
            for (auto &t : instances) {
                if (t.pos.z < -460.f || t.pos.z > -180.f || t.pos.y > 9.f)
                    continue;
                const auto &path = tuileries::path;
                auto it = std::lower_bound(std::begin(path), std::end(path), t.pos.x,
                                           [](const auto &a, float x) { return a.x < x; });
                if (it == std::begin(path) || it == std::end(path))
                    continue;
                const auto &a = it[-1], &end = *it;
                const double k = (t.pos.x - a.x) / (end.x - a.x);
                const double dz = t.pos.z - std::lerp(a.z, end.z, k);
                if (std::abs(dz) > 5.6 || a.u < 86.18 || end.u > tuileries::end)
                    continue;
                const double u = std::lerp(a.u, end.u, k) - dz * std::lerp(a.nx, end.nx, k);
                const double roof = tuileries::point(u, 0., 4.35).y;
                t.pos.y = std::max(t.pos.y, float(roof + .055 + .44 * t.scale));
            }
        }
        return instances;
    }
    std::vector<QuayVertex> load(unsigned i, std::vector<Tree> *renderTrees = nullptr) const {
        const auto &b = blocks.at(i);

        if (i == 1964 && !louvreApron.empty())
            return louvreApron;
        if (i == ienaBlock)
            return ienaAprons;
        if (b.layer != 3) {
            if (paris && b.layer == 1)
                if (auto fix = galleries.corrected.find(i); fix != galleries.corrected.end())
                    return fix->second;
            std::vector<QuayVertex> vertices(b.count * 3);
            inflateBlock(vertices.data(), vertices.size() * sizeof(QuayVertex), b.bytes, b.offset, b.part);
            // Correct the original stonework before the drawable and the
            // collision cache diverge. Leave replacement surveys untouched.
            if (paris && !b.layer) {
                // The first four cells east of Faubourg now have a real
                // road and colour tile. Keep the distant skyline untextured.
                if (b.lo.x >= 8192 && b.hi.x <= 8704 && b.overlayArea &&
                    std::string_view(districtFiles[b.overlayArea - 1]) == "vincennes.ikh")
                    for (auto &v : vertices)
                        if (v.id == 0)
                            v.id = 5;
                quais_profils::fit(i, vertices);
                if (i == 2288 || i == 2289)
                    quai_petit_pont::fit(i, vertices);
                if (i == 2225 || i == 2289)
                    parvis_notre_dame::fit(i, vertices);
            }
            // The south elevation at 17-19 boulevard Haussmann has dressed
            // stone, not strip glazing. Keep the existing storefront flag, UVs,
            // doorway and measured extents. Only the two original faces qualify.
            if (paris && i == 13918 && b.layer == 1) {
                for (auto &v : vertices)
                    if (v.id == 15 && v.params == 22 && v.n[0] == 27 && v.n[2] == -124 &&
                        ((std::abs(v.p.x - 3327.2f) < .002f && std::abs(v.p.z + 1719.505f) < .002f) ||
                         (std::abs(v.p.x - 3266.4f) < .002f && std::abs(v.p.z + 1732.805f) < .002f))) {
                        v.params = 17;
                        v.rgb[0] = 211;
                        v.rgb[1] = 200;
                        v.rgb[2] = 182;
                    }
            }
            if (paris && !b.layer && i == 1106)
                gradeEtoile(vertices);
            if (paris && !b.detail && b.overlaps({{2763, 10, -927}, {2898, 13.06f, -854}}))
                trimGallery(vertices);
            if (paris && b.layer == 1 && b.overlaps(Richelieu::pavilion))
                Richelieu::trim(vertices);
            if (paris && b.overlayArea)
                rail::trimStation(vertices, districtFiles[b.overlayArea - 1], i);
            return vertices;
        }
        auto instances = treeInstances(i);
        std::vector<QuayVertex> vertices;
        size_t count = 0;
        for (const auto &t : instances)
            count += trees[int(t.model) - 5].size();
        vertices.reserve(count);
        for (const auto &t : instances) {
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
        const bool jump = focus(F(p));
        Bounds ray{F(p.x, bottom, p.z), F(p)};
        if (jump && paris)
            prepareJump(ray);
        for (auto &s : nearby)
            if (blocks[s.index].overlaps(ray))
                physics(s).lower(p, bottom, out, &s.near);
    }
    bool hit(const Bounds &box, V p, V inv, const Surface *floor, Surface *impact = nullptr) const {
        std::lock_guard lock(cacheGuard);
        focus(F(p));
        for (auto &s : nearby)
            if (blocks[s.index].overlaps(box) && physics(s).hit(box, p, inv, floor, impact, &s.near))
                return true;
        return false;
    }
    ActorHit vehicleContact(V p, double seconds, V radius, bool boatsOnly) const {
        std::lock_guard lock(cacheGuard);
        focus(F(p));
        for (unsigned i : traffic) {
            const Car &car = cars[i];
            if (boatsOnly && !car.barge())
                continue;
            const auto pose = car.motion(seconds, paris);
            V normal;
            double depth;
            if (!Car::touchesPose(p, radius.x, &normal, pose, car.barge(), false, radius.y, &depth))
                continue;
            // Differentiate the odometer, not the wrapped position. A car
            // starting another lap must never kick the aircraft across town.
            double speed = abs(car.speed);
            if (paris && !car.barge())
                speed += 1.8 * .64 * cos(seconds * .64 + car.start * .82);
            return {car.barge() ? "Impact avec un bateau" : "Impact avec un véhicule", normal,
                    speed * V(pose.axis), depth};
        }
        return {};
    }
    bool carHit(V p, double seconds, double radius, V *normal = nullptr, bool boatsOnly = false) const {
        auto hit = vehicleContact(p, seconds, V(radius), boatsOnly);
        if (hit.cause && normal)
            *normal = hit.normal;
        return hit.cause != nullptr;
    }
};
} // namespace ik
