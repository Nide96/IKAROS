#pragma once
#include "vegetation.hpp"
#include "perth_boughs.hpp"
#include "resources.hpp"
namespace ik {
// Coverage samples are kept only until the post-processing pass.
// Preserve the depth buffer used for glare, focus and crash effects.
struct QuayAA {
    GLuint fbo = 0, rgba = 0, depth = 0;
    GLenum format = 0, depthFormat = 0;
    int w = 0, h = 0, samples = 0;
    bool begin(const Target &target) {
        if (!fbo) {
            GLint limit;
            glGetIntegerv(GL_MAX_SAMPLES, &limit);
            samples = limit >= 4 ? 4 : limit >= 2 ? 2 : 0;
            if (!samples)
                return false;
            glGenFramebuffers(1, &fbo);
            glGenRenderbuffers(1, &rgba);
            glGenRenderbuffers(1, &depth);
        }
        if (!samples)
            return false;
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        if (w != target.w || h != target.h || format != target.format || depthFormat != target.depthFormat) {
            w = target.w;
            h = target.h;
            format = target.format;
            depthFormat = target.depthFormat;
            auto attach = [&](GLuint id, GLenum type, GLenum point) {
                glBindRenderbuffer(GL_RENDERBUFFER, id);
                glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, type, w, h);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, point, GL_RENDERBUFFER, id);
            };
            attach(rgba, format, GL_COLOR_ATTACHMENT0);
            // Depth blits require identical source and destination formats.
            attach(depth, depthFormat, GL_DEPTH_ATTACHMENT);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                glBindFramebuffer(GL_FRAMEBUFFER, target.fbo);
                samples = 0;
                return false;
            }
        }
        glEnable(GL_MULTISAMPLE);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return true;
    }
    void resolve(const Target &target) const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target.fbo);
        glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, target.fbo);
    }
};
struct Grove {
    struct Instance {
        glm::vec4 base, angle;
    };
    struct Species {
        GLuint vao = 0, vbo = 0, stream = 0;
        int vertices = 0;
        int extra = 0;
        std::vector<Instance> sources, batch, fringe;
    };
    static_assert(sizeof(Instance) == 32);
    static constexpr int quayModels = 12;
    std::array<Species, quayModels + 6> models;
    unsigned first = 0, limit = 0;
    // Append small leaf sprays to the existing model, never to the collision
    // mesh. Positions are sampled once in object space and move with the branch.
    static void foliage(std::vector<QuayVertex> &mesh) {
        uint32_t state = 7139;
        auto unit = [&]() {
            state = 1664525u * state + 1013904223u;
            return (state >> 8) * (1.f / 16777216.f);
        };
        const size_t count = mesh.size();
        for (size_t i = 0; i < count; i += 3) {
            QuayVertex v = mesh[i];
            if (v.id != 6)
                continue;
            F p = v.p, a = mesh[i + 1].p - p, b = mesh[i + 2].p - p;
            float area = .5f * glm::length(glm::cross(a, b));
            F n = F(v.n[0], v.n[1], v.n[2]);
            if (glm::dot(n, n) < 1.f)
                continue;
            n = glm::normalize(n);
            int clusters = std::min(16, int(area * (area > 2.f ? 1.65f : 1.17f) + unit()));
            for (int j = 0; j < clusters; j++) {
                float u = unit(), w = unit();
                if (u + w > 1.f) {
                    u = 1.f - u;
                    w = 1.f - w;
                }
                F center = p + u * a + w * b;
                F axis = std::abs(n.y) < .96f ? U : F(0, 0, 1);
                F x = glm::normalize(glm::cross(axis, n));
                F z = glm::cross(n, x);
                float size = .51f + unit() * .34f, angle = unit() * 6.283185f;
                F side = (x * std::cos(angle) + z * std::sin(angle)) * size;
                F tip = (n * .81f + glm::cross(n, side) * .54f) * size;
                v.params = uint8_t(255.f * unit());
                for (int k : {0, 1, 2, 2, 1, 3}) {
                    v.p = center + ((k & 1) ? side : -side) + ((k & 2) ? tip : -tip);
                    v.uv[0] = (k & 1) ? 0x3c00 : 0;
                    v.uv[1] = (k & 2) ? 0x3c00 : 0;
                    mesh.push_back(v);
                }
            }
        }
    }
    static void upload(Species &m, std::vector<QuayVertex> &verts, bool district = false) {
        m.vertices = int(verts.size());
        if (district) {
            auto first = std::find_if(verts.begin(), verts.end(),
                                      [](const auto &v) { return v.id >= canopy::firstSpray; });
            m.vertices = int(first - verts.begin());
        } else
            foliage(verts);
        m.extra = int(verts.size()) - m.vertices;
        glGenVertexArrays(1, &m.vao);
        glBindVertexArray(m.vao);
        glGenBuffers(1, &m.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(QuayVertex), verts.data(), GL_STATIC_DRAW);
        auto attr = [](int i, int n, GLenum type, bool norm, size_t start) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, n, type, norm, sizeof(QuayVertex), reinterpret_cast<void *>(start));
        };
        attr(0, 3, GL_FLOAT, false, 0);
        attr(1, 3, GL_BYTE, true, 12);
        attr(2, 4, GL_UNSIGNED_BYTE, true, 16);
        attr(3, 2, GL_HALF_FLOAT, false, 20);
        attr(4, 1, GL_UNSIGNED_BYTE, false, 15);
        glGenBuffers(1, &m.stream);
        glBindBuffer(GL_ARRAY_BUFFER, m.stream);
        for (unsigned k = 0; k < 2; k++) {
            glEnableVertexAttribArray(5 + k);
            glVertexAttribPointer(5 + k, 4, GL_FLOAT, false, sizeof(Instance),
                                  reinterpret_cast<void *>(16ul * k));
            glVertexAttribDivisor(5 + k, 1);
        }
    }
    void init(const Perth &map) {
        if (limit || models[5].vao)
            return;
        if (map.metro.paris) {
            unsigned i = 5;
            for (auto verts : map.metro.treeModels())
                upload(models[i++], verts);
            return;
        }
        std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(resource("assets/perth/groves.ikg").c_str(), "rb"), gzclose);
        auto read = [&](void *data, size_t n) {
            if (!f || (n && gzread(f.get(), data, n) != int(n)))
                throw std::runtime_error("Perth • végétation HD incomplète");
        };
        char magic[4];
        read(magic, 4);
        read(&first, 4);
        read(&limit, 4);
        if (memcmp(magic, "IKG1", 4) || first >= limit || limit > map.vertices.size())
            throw std::runtime_error("Perth • secteurs de végétation invalides");
        size_t trees = 0;
        for (int k = 0; k < quayModels; ++k) {
            auto &m = models[k];
            unsigned n, instances;
            read(&n, 4);
            read(&instances, 4);
            if (!n || n > 50000 || n % 3 || instances > 50000)
                throw std::runtime_error("Perth • modèle végétal invalide");
            std::vector<QuayVertex> verts(n);
            m.sources.resize(instances);
            trees += instances;
            read(verts.data(), n * sizeof(QuayVertex));
            read(m.sources.data(), instances * sizeof(Instance));
            upload(m, verts);
        }
        if (gzgetc(f.get()) != -1 || !gzeof(f.get()))
            throw std::runtime_error("Perth • archive de végétation invalide");
        for (unsigned k = 0; k < 6; ++k) {
            auto mesh = perthBoughs::build(map.metro.treeModels()[k % 3], k % 3, k < 3);
            upload(models[quayModels + k], mesh, true);
        }
        std::cout << "Perth • " << trees << " arbres du quai, 3 essences de quartier à deux niveaux\n";
    }
    void begin() {
        for (auto &m : models)
            m.batch.clear();
    }
    void district(const Metro::Tree &tree, F eye, bool mirror) {
        const F d = tree.pos + U * (5.f * tree.scale) - eye;
        const float reach = mirror ? perthBoughs::reflectionRange : perthBoughs::closeRange;
        bool near = glm::dot(d, d) < sq(reach * std::clamp(tree.scale, .8f, 1.3f));
        models[quayModels + int(tree.model) - 5 + (near ? 0 : 3)].batch.push_back(
            {glm::vec4(tree.pos, tree.scale), glm::vec4(tree.angle, tree.tint)});
    }
    int draw(const glm::vec4 (&planes)[6], F eye, bool mirror, float detail, bool leaves) {
        int submitted = 0;
        // Keep trunks and foliage together across LOD transitions.
        for (int i = 0; i < quayModels; i++)
            for (const auto &tree : models[i].sources) {
                F center = F(tree.base) + U * (5.f * tree.base.w);
                float dd = glm::dot(center - eye, center - eye);
                if (dd > sq((mirror ? 420.f : 825.f) * detail))
                    continue;
                bool visible = true;
                for (auto plane : planes)
                    if (glm::dot(plane, glm::vec4(center, 1.f)) <
                        -16.f * tree.base.w * glm::length(F(plane))) {
                        visible = false;
                        break;
                    }
                if (!visible)
                    continue;
                bool detailed =
                    dd < sq((mirror ? 90.f : 215.f) * detail * std::clamp(tree.base.w, .8f, 1.3f));
                int lod = (!detailed && (i < 4 || i >= 10)) ? 5 + i % 3 : i;
                models[lod].batch.push_back(tree);
                if (leaves && dd < sq(162.f))
                    models[lod].fringe.push_back(tree);
            }
        for (auto &m : models) {
            if (m.batch.empty())
                continue;
            glBindVertexArray(m.vao);
            glBindBuffer(GL_ARRAY_BUFFER, m.stream);
            glBufferData(GL_ARRAY_BUFFER, m.batch.size() * sizeof(Instance), m.batch.data(), GL_STREAM_DRAW);
            glDrawArraysInstanced(GL_TRIANGLES, 0, m.vertices, m.batch.size());
            submitted += m.vertices * m.batch.size() / 3;
        }
        return submitted;
    }
    int drawLeaves() {
        int vertices = 0;
        for (size_t i = 0; i < models.size(); ++i) {
            auto &m = models[i];
            if (i >= quayModels) {
                // Both passes share the exact same instance buffer.
                if (!m.batch.empty() && m.extra) {
                    glBindVertexArray(m.vao);
                    glDrawArraysInstanced(GL_TRIANGLES, m.vertices, m.extra, m.batch.size());
                    vertices += m.extra * m.batch.size();
                }
                continue;
            }
            if (m.fringe.empty())
                continue;
            glBindVertexArray(m.vao);
            glBindBuffer(GL_ARRAY_BUFFER, m.stream);
            glBufferData(GL_ARRAY_BUFFER, m.fringe.size() * sizeof(Instance), m.fringe.data(),
                         GL_STREAM_DRAW);
            glDrawArraysInstanced(GL_TRIANGLES, m.vertices, m.extra, m.fringe.size());
            vertices += m.extra * m.fringe.size();
            m.fringe.clear();
        }
        return vertices;
    }
};
// One instanced draw for close grass. Patch roots stay in world coordinates
// and use the same terrain triangles as the landing gear.
struct Lawn {
    struct Patch {
        F center, normal, tint;
    };
    Shader program;
    GLuint vao = 0, stream = 0;
    F anchor{1e6f};
    std::vector<Patch> patches;
    void init() {
        program.make(std::string("#version 330 core\n") + vegetation::plantGLSL + R"GL(
layout(location=0) in vec3 center;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 tint;
uniform mat4 vp,lightVP;
uniform vec3 aircraft;
uniform float time;
uniform int lighting;
uniform sampler2DShadow shade;
out vec3 green;
uint hash(uint a) {
    a^=a>>16u; a*=0x7feb352du; a^=a>>15u;
    a*=0x846ca68bu; return a^(a>>16u);
}
void main() {
    int k=gl_VertexID/3;
    int corner=gl_VertexID%3;
    vec2 grid=vec2(k%52,k/52);
    uint seed=hash(uint(int(center.x*2.))*65983u+uint(int(center.z*2.))*74851u+uint(k));
    vec4 r=vec4(uvec4(seed,seed>>8u,seed>>16u,seed>>24u)&255u)/255.;
    vec2 jitter=(grid+r.xy*1.35-.175)/52.-.5;
    vec3 root=center+vec3(jitter.x,-dot(jitter,normal.xz)/normal.y,jitter.y);
    vec3 delta=root-aircraft;
    if(dot(delta,delta)>19.) {green=vec3(0.); gl_Position=vec4(0.,2.,0.,1.); return;}
    float fade=1.-smoothstep(1.7,4.35,length(delta));
    vec3 gust=downwash(root);
    uint angle=hash(seed+1339u);
    vec2 dir=normalize(vec2(float(angle&255u),float((angle>>8u)&255u))-127.5);
    float tip=corner==2 ? 1.:0.;
    float wave=sin(root.x*3.+root.z*1.6+time*2.2);
    vec2 lean=breeze(vec2(.005*wave+.006,.004*wave))+dir*(.002+.016*r.w);
    lean+=.17*gust.xz;
    vec3 p=root;
    p.xz+=fade*mix((float(corner)*2.-1.)*vec2(-dir.y,dir.x)*(.0011+.0014*r.x),lean,tip);
    p.y+=tip*fade*(.013+.026*r.z)*(1.+6.*gust.y)-.001;
    vec3 sc=(lightVP*vec4(root,1.)).xyz*.5+.5;
    float lit=texture(shade,sc-vec3(0.,0.,.00024));
    float contact=exp(-dot(delta.xz,delta.xz)*55.-3.*abs(delta.y));
    green=tint*(vec3(.42,.55,.49)+lit*vec3(.20,.17,.08))*(.84+.38*r.w)*(.83+tip*.52)*(1.-.84*contact);
    if(lighting==2) green*=vec3(.39,.50,.68);
    gl_Position=vp*vec4(p,1.);
}
)GL",
                     R"GL(#version 330 core
in vec3 green;
out vec4 color;
void main(){color=vec4(green,1.);}
)GL");
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &stream);
        glBindBuffer(GL_ARRAY_BUFFER, stream);
        for (unsigned k = 0; k < 3; ++k) {
            glEnableVertexAttribArray(k);
            glVertexAttribPointer(k, 3, GL_FLOAT, GL_FALSE, sizeof(Patch),
                                  reinterpret_cast<void *>(k * sizeof(F)));
            glVertexAttribDivisor(k, 1);
        }
    }
    void rebuild(F cell) {
        const auto &map = perthMap();
        anchor = cell;
        patches.clear();
        for (int x = -5; x <= 5; ++x)
            for (int z = -5; z <= 5; ++z) {
                if (x * x + z * z > 32)
                    continue;
                V p = V(cell) + V(x + .5, 1., z + .5);
                int i = clamp(int((p.x / 5850. + .5) * 3072), 0, 3071),
                    j = clamp(int((p.z / 5850. + .5) * 3072), 0, 3071);
                auto rgb = &map.atlas[3 * (j * 3072 + i)];
                if (max(abs(p.x), abs(p.z)) > 2750.) {
                    i = clamp(int((p.x / 15600. + .5) * 4096), 0, 4095);
                    j = clamp(int((p.z / 15600. + .5) * 4096), 0, 4095);
                    rgb = &map.metro.atlas[3 * (j * 4096 + i)];
                }
                if (rgb[1] < (rgb[0] + rgb[2]) * .5 + 16)
                    continue;
                auto s = map.below(p, 6.);
                if (s.kind != Site::Terrain || !s.supports())
                    continue;
                bool planar = true;
                for (double dx : {-.5, .5})
                    for (double dz : {-.5, .5}) {
                        auto corner = map.below(p + V(dx, .25, dz), 6.5);
                        if (corner.kind != Site::Terrain || abs(s.gap(corner.point)) > .012)
                            planar = false;
                    }
                if (planar)
                    patches.push_back({F(s.point), F(s.normal), F(rgb[0], rgb[1], rgb[2]) / 255.f});
            }
    }
    int draw(M vp, M lightVP, F aircraft, float time, const vegetation::Flow &plants, const glm::vec4 (&planes)[6], int light) {
        auto cell = glm::floor(aircraft);
        if (anchor != cell)
            rebuild(cell);
        std::array<Patch, 121> visible;
        int count = 0;
        for (auto &patch : patches) {
            F delta = patch.center - aircraft;
            if (glm::dot(delta, delta) > 5.11f * 5.11f)
                continue;
            bool inside = true;
            for (auto plane : planes)
                if (glm::dot(plane, glm::vec4(patch.center, 1.f)) < -.78f * glm::length(F(plane))) {
                    inside = false;
                    break;
                }
            if (inside)
                visible[count++] = patch;
        }
        if (!count)
            return 0;
        glBindBuffer(GL_ARRAY_BUFFER, stream);
        glBufferData(GL_ARRAY_BUFFER, count * sizeof(Patch), visible.data(), GL_STREAM_DRAW);
        program.use();
        program.set("vp", vp);
        program.set("lightVP", lightVP);
        program.set("shade", 10);
        program.set("aircraft", aircraft);
        plants.apply(program);
        program.set("lighting", light);
        program.set("time", time);
        glBindVertexArray(vao);
        glDrawArraysInstanced(GL_TRIANGLES, 0, 3 * 52 * 52, count);
        return 52 * 52 * count;
    }
};
} // namespace ik
