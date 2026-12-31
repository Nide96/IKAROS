#pragma once
#include "sim.hpp"
#include "camera.hpp"
#include "alpine.hpp"
#include "shore.hpp"
#include "blackbox.hpp"
#include "rotor_wash.hpp"
#include "water_surface.hpp"
#include "shaders.hpp"
#include "airlight.hpp"
#include "lighting.hpp"
#include "spray.hpp"
#include "startup_progress.hpp"
#include <epoxy/egl.h>
#include <png.h>
#include <stdexcept>
namespace ik {
struct Offscreen {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext ctx = EGL_NO_CONTEXT;
    void init(int w, int h) {
        display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (!eglInitialize(display, nullptr, nullptr) || !eglBindAPI(EGL_OPENGL_API))
            throw std::runtime_error("EGL indisponible. Essayer EGL_PLATFORM=surfaceless.");
        EGLint cfg[] = {
            EGL_SURFACE_TYPE,    EGL_PBUFFER_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,  EGL_NONE};
        EGLConfig config;
        EGLint count = 0;
        if (!eglChooseConfig(display, cfg, &config, 1, &count) || count < 1)
            throw std::runtime_error("Configuration EGL");
        EGLint pb[] = {EGL_WIDTH, w, EGL_HEIGHT, h, EGL_NONE};
        surface = eglCreatePbufferSurface(display, config, pb);
        EGLint attr[] = {EGL_CONTEXT_MAJOR_VERSION,
                         3,
                         EGL_CONTEXT_MINOR_VERSION,
                         3,
                         EGL_CONTEXT_OPENGL_PROFILE_MASK,
                         EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
                         EGL_NONE};
        ctx = eglCreateContext(display, config, EGL_NO_CONTEXT, attr);
        if (!eglMakeCurrent(display, surface, surface, ctx))
            throw std::runtime_error("Contexte OpenGL");
    }
    ~Offscreen() {
        if (display != EGL_NO_DISPLAY) {
            eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            eglDestroyContext(display, ctx);
            eglDestroySurface(display, surface);
            eglTerminate(display);
        }
    }
};
inline void capture(int w, int h, const std::string &path) {
    std::vector<unsigned char> data(3 * w * h);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    for (int y = 0; y < h / 2; y++)
        std::swap_ranges(data.begin() + 3 * w * y, data.begin() + 3 * w * (y + 1),
                         data.begin() + 3 * w * (h - y - 1));
    png_image img{};
    img.version = PNG_IMAGE_VERSION;
    img.width = w;
    img.height = h;
    img.format = PNG_FORMAT_RGB;
    if (!png_image_write_to_file(&img, path.c_str(), false, data.data(), 0, nullptr))
        throw std::runtime_error(img.message);
}
struct Shader {
    GLuint id = 0;
    void make(const std::string &v, const std::string &f) {
        id = glCreateProgram();
        char log[4096]{};
        int ok;
        for (auto &text : {v, f}) {
            GLuint s = glCreateShader(text == v ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER);
            auto p = text.c_str();
            glShaderSource(s, 1, &p, nullptr);
            glCompileShader(s);
            glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
            if (!ok) {
                glGetShaderInfoLog(s, sizeof(log), nullptr, log);
                throw std::runtime_error(log);
            }
            glAttachShader(id, s);
            glDeleteShader(s);
        }
        glLinkProgram(id);
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            glGetProgramInfoLog(id, sizeof(log), nullptr, log);
            throw std::runtime_error(log);
        }
    }
    void use() const { glUseProgram(id); }
    int loc(const char *key) const { return glGetUniformLocation(id, key); }
    void set(const char *k, int v) const { glUniform1i(loc(k), v); }
    void set(const char *k, float v) const { glUniform1f(loc(k), v); }
    void set(const char *k, F2 v) const { glUniform2fv(loc(k), 1, glm::value_ptr(v)); }
    void set(const char *k, F v) const { glUniform3fv(loc(k), 1, glm::value_ptr(v)); }
    void set(const char *k, glm::vec4 v) const { glUniform4fv(loc(k), 1, glm::value_ptr(v)); }
    void set(const char *k, const M &v) const { glUniformMatrix4fv(loc(k), 1, GL_FALSE, glm::value_ptr(v)); }
};
inline void sampling() {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    for (auto t : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T})
        glTexParameteri(GL_TEXTURE_2D, t, GL_CLAMP_TO_EDGE);
}
inline void bindTexture(GLuint tex, int i = 0) {
    glActiveTexture(GL_TEXTURE0 + i);
    glBindTexture(GL_TEXTURE_2D, tex);
}
struct Target {
    GLuint fbo = 0, tex = 0, z = 0;
    GLenum format = GL_RGBA8, depthFormat = GL_DEPTH_COMPONENT24;
    GLint depthFilter = GL_NEAREST;
    int w = 0, h = 0;
    void resize(int x, int y, GLenum storage = GL_RGBA8, GLenum depth = GL_DEPTH_COMPONENT24) {
        if (x == w && y == h && storage == format && depth == depthFormat)
            return;
        format = storage;
        depthFormat = depth;
        w = x;
        h = y;
        if (!fbo) {
            glGenFramebuffers(1, &fbo);
            glGenTextures(1, &tex);
            glGenTextures(1, &z);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        bindTexture(tex);
        sampling();
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        bindTexture(z);
        sampling();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, depthFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, depthFilter);
        glTexImage2D(GL_TEXTURE_2D, 0, depthFormat, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Framebuffer incomplet");
    }
    void bind() {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, w, h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
};
// Ombres de la zone d'entraînement. Pas de rendu par caméra ni par reflet.
// La texture et son programme ne sont créés qu'en profil Élevé.
struct SunMap {
    Shader shader;
    GLuint fbo = 0, depth = 0, trees = 0;
    M vp{1};
    int cached = -1;
    bool course = false;
    static constexpr int width = 2048, height = 1024;
    void init() {
        shader.make(shadowVs, shadowFs);
        glActiveTexture(GL_TEXTURE0);
        trees = spruceMap(true);
        glGenFramebuffers(1, &fbo);
        glGenTextures(1, &depth);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        bindTexture(depth);
        sampling();
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT,
                     GL_UNSIGNED_INT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Carte des ombres indisponible");
    }
    void update(float dawn, bool showCourse, const Buffer &cabin, const Buffer &gates, const Buffer &pines,
                const std::vector<Stand> &blocks) {
        int key = int(roundf(dawn * 1440));
        if (cached == key && showCourse == course)
            return;
        if (!depth)
            init();
        cached = key;
        course = showCourse;
        float t = key / 1440.f;
        F sun = glm::normalize(F(.23 + .25 * t, .324 + .32 * t, -1.));
        F center(-14, 6, -56);
        vp =
            glm::ortho(-89.f, 89.f, -44.5f, 44.5f, .5f, 350.f) * glm::lookAt(center + sun * 175.f, center, U);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, width, height);
        glEnable(GL_DEPTH_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.35f, 2.f);
        shader.use();
        shader.set("sunVP", vp);
        bindTexture(trees, 6);
        shader.set("spruce", 6);
        shader.set("needles", 0);
        if (course)
            gates.draw();
        cabin.draw();
        shader.set("needles", 1);
        for (auto &b : blocks)
            if (glm::length(b.center - center) < 166.f)
                pines.draw(b.first, b.size);
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
};
} // namespace ik
#include "perth_render.hpp"
#include "fragments.hpp"
namespace ik {
struct Camera : CameraRig {
    float depthDifferenceScale = 0;
    M vp, skyRays;
    void aim(const Pose &a, float t, float aspect, bool title, int cam, F2 look = F2(0), WaterView wet = {},
             bool city = false, Mode mode = GPS, bool paris = false, bool reverseZ = false,
             ImpactView hit = {}, const AcroProfile &acro = {}, const Params *gps = nullptr) {
        place(a, t, aspect, title, cam, look, wet, city, mode, paris, hit, acro, gps);
        float nearZ = fpv ? .038f : .075f, farZ = city ? 5900.f : 3100.f;
        // Maps (reflectedDepth - waterDepth) to the difference in reciprocal distances.
        depthDifferenceScale = (reverseZ ? -1.f : 1.f) * (1.f / nearZ - 1.f / farZ);
        M projection = glm::perspective(glm::radians(fov), aspect, nearZ, farZ);
        if (reverseZ) {
            // GL_ZERO_TO_ONE: the near plane maps to 1, the far plane to 0.
            projection[2][2] = nearZ / (farZ - nearZ);
            projection[3][2] = farZ * projection[2][2];
        }
        if (city) {
            // At kilometre-scale coordinates (eye + dir) - eye jitters as the
            // camera moves. Keep both camera axes and sky rays translation-free.
            M rotation = glm::lookAt(F(0.f), dir, vertical);
            vp = glm::translate(projection * rotation, -eye);
            skyRays =
                glm::scale(glm::transpose(rotation), F(1.f / projection[0][0], 1.f / projection[1][1], -1));
            skyRays[3] = glm::vec4(0);
        } else
            vp = projection * glm::lookAt(eye, eye + dir, vertical);
    }
};
} // namespace ik
#include "temporal.hpp"
#include "paris_animation.hpp"
namespace ik {
struct Renderer {
    TemporalAA temporal;
    ParisAnimation animation;
    int weather=0;
    struct StreamStats {
        double ms = 0;
        unsigned blocks = 0;
        int ready = 0, decoded = 0;
        unsigned warmed = 0, reused = 0;
        bool lamps = false;
        int tileCopies = 0;
        double geometryMs = 0, tilesMs = 0, shadowsMs = 0;
    } streamStats;
    PerthRenderer city, parisCity;
    int W = 0, H = 0, quality = 1;
    // The light preset is independent of the pilot's texture and scale choices.
    int cityLight = 1;
    bool alpineLight = true;
    bool clipControl = false;
    // Keep an active effect for two small adaptive resolution steps. Otherwise
    // crossing a threshold repeatedly toggles the look of the entire street.
    struct ParisPasses {
        bool msaa = false, contacts = false, mirror = false;
        void update(float resolution) {
            msaa = resolution >= (msaa ? .75f : .80f);
            contacts = resolution >= (contacts ? .80f : .85f);
            mirror = resolution >= (mirror ? .95f : 1.f);
        }
    } parisPasses;
    int lighting(bool perth) const { return quality == 2 ? (perth ? cityLight : int(alpineLight)) : 0; }
    float scale = .85;
    bool economyMirror = false;
    F sun = glm::normalize(F(.23, .324, -1));
    // Interpolate the shoreline mask at the same resolution as the reflection.
    // Other depth buffers must retain exact samples for occlusion and reprojection.
    Target scene, refl{.depthFilter = GL_LINEAR}, fog, halo, blur;
    float dawn = 0;
    bool ribbon = false, phantom = false;
    Pose ghost;
    const Log *track = nullptr;
    GLuint sprayVAO = 0, sprayVBO = 0;
    std::vector<DustPoint> dots;
    GLuint empty = 0, noiseTex = 0;
    Shader standard, detailed, sky, post, mist, spray, glow, diffuseGlow, sheets, lens;
    Plume plume;
    Fragments fragments;
    SunMap daylight;
    Buffer stationsMesh, meadow, pines, water, props, drone, blades;
    Terrain landscape, farland;
    std::array<int, 2> terrainTriangles{};
    GLuint shade = 0, spruce = 0;
    std::vector<Stand> blocks;
    Camera cam;
    void init() {
        std::cout << "GL " << glGetString(GL_RENDERER) << " / " << glGetString(GL_VERSION) << std::endl;
        const char *opt = std::getenv("IKAROS_REVERSE_Z");
        clipControl = (!opt || std::strcmp(opt, "0") != 0) &&
                      (epoxy_gl_version() >= 45 || epoxy_has_gl_extension("GL_ARB_clip_control"));
        glGenVertexArrays(1, &empty);
        startup::signal(startup::Stage::Pipelines);
        sky.make(screenVs, std::string(commonFs) + skyFs);
        standard.make(worldVs, std::string(commonFs) + "const bool detailed=false;\n" + quayLightFs +
                                   ik::water::surfaceGLSL + airlightGLSL + worldFs);
        post.make(screenVs, postFs);
        temporal.init();
        glow.make(screenVs, haloFs);
        sheets.make(sprayVs, sprayFs);
        lens.make(screenVs, lensFs);
        plume.init();
        fragments.init();
        startup::signal(startup::Stage::Textures);
        glGenTextures(1, &noiseTex);
        bindTexture(noiseTex);
        std::vector<unsigned char> tex(256 * 256);
        for (unsigned i = 0; i < tex.size(); ++i)
            tex[i] = int(256 * unit(i));
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 256, 256, 0, GL_RED, GL_UNSIGNED_BYTE, tex.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        meadow.init(grass(landscape.init(alpineDetail)));
        farland.init(122);
        pines.init(forestMesh(blocks));
        water.init(lake());
        shade = forestLight();
        spruce = spruceMap();
        stationsMesh.init(outposts());
        props.init(course());
        drone.init(airframe());
        mist.make(screenVs, std::string(commonFs) + fogFs);
        spray.make(dustVs, dustFs);
        glGenVertexArrays(1, &sprayVAO);
        glGenBuffers(1, &sprayVBO);
        glBindVertexArray(sprayVAO);
        glBindBuffer(GL_ARRAY_BUFFER, sprayVBO);
        for (unsigned i = 0; i < 4; i++) {
            int offset[] = {0, 3, 6, 7};
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, i < 2 ? 3 : 1, GL_FLOAT, GL_FALSE, sizeof(DustPoint),
                                  (void *)(sizeof(float) * offset[i]));
        }
        blades.init(rotor());
    }
    void particles(const Flight &f, float t) {
        dots.clear();
        if (ribbon)
            for (int j = 0; j < 210; j++) {
                float u = (j + std::fmod(t * .98f, 1.f)) / 30;
                F p(linePoint(u));
                float along = glm::dot(p - cam.eye, cam.dir);
                if (along < 2.1f || u < float(f.passed) || (u > 5.f && j % 5) || (f.grounded && u < 1.38f))
                    continue;
                float peak = powf(max(.0f, cosf(4.5f * u - t * 4.2f)), 12);
                float size = (.088f + .078f * peak) * float(sm(2., 5., along));
                F hue = glm::mix(F(1, .73, .28), F(.17, .95, .88), float(sm(4., 5., u)));
                dots.push_back({p, hue, size, 1});
            }
        if (track) {
            size_t stride = max(size_t(1), track->frames.size() / 2300);
            for (size_t j = 0; j < track->frames.size(); j += stride) {
                const auto &s = track->frames[j];
                if (glm::distance(F(s.a.p), cam.eye) < .38f)
                    continue;
                dots.push_back({F(s.a.p), s.t <= f.flying ? F(.16, 1, .87) : F(.57, .73, .84), .092f, 1});
            }
        }
        auto p = f.a.p;
        double ground = height(p.x, p.z);
        bool green = ground > .1;
        for (auto padPos : {start, finish})
            if (horiz(p - padPos) < pad) {
                ground = padPos.y;
                green = false;
            }
        float lift = float(clamp((2.3 - p.y + max(0., ground)) * .54, 0., 1.) * sat(f.a.rpm / 7800));
        if (lift > .02 && quality)
            for (int j = 1; j <= 140; j++) {
                float age = std::fmod(unit(j * 131) + t * (.9 + .38 * unit(j * 5)), 1.);
                float a = unit(j * 47) * 6.284 + age * .3;
                float radius = .14 + age * lift * (.75 + unit(j * 7));
                F pos =
                    F(p.x, max(0., ground) + .028 + lift * sin(pi * age) * (.042 + .28 * unit(j * 9)), p.z) +
                    radial(a) * radius;
                bool leaf = green && j % 6 == 0;
                dots.push_back({pos,
                                green        ? F(.76, .64, .19)
                                : ground < 0 ? F(.82, .93, 1.)
                                             : F(.99, .88, .68),
                                float((leaf ? .061 : .029) * lift * (1 - age)), leaf ? 2.f : 0.f});
            }
        if (dots.empty())
            return;
        spray.use();
        spray.set("vp", cam.vp);
        spray.set("height", float(scene.h));
        glBindVertexArray(sprayVAO);
        glBindBuffer(GL_ARRAY_BUFFER, sprayVBO);
        glBufferData(GL_ARRAY_BUFFER, dots.size() * sizeof(DustPoint), dots.data(), GL_STREAM_DRAW);
        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDrawArrays(GL_POINTS, 0, dots.size());
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glDisable(GL_PROGRAM_POINT_SIZE);
    }
    void profile(int q, int percent = 0) {
        parisPasses = {};
        quality = q;
        scale = percent ? clamp(percent, 50, 125) / 100.f : q == 0 ? .67f : q == 1 ? .85f : 1.f;
    }
    void render(int w, int h, const Flight &f, float t, int menu, int camera, F2 look = F2(0),
                WaterView wet = {}, ImpactView hit = {}, bool gpsMount = false) {
        auto &city = f.paris ? parisCity : this->city;
        city.paris = f.paris;
        const int light = lighting(f.perth);
        const GLenum format = light ? GL_RGBA16F : GL_RGBA8;
        sun = glm::normalize(F(.23 + .25 * dawn, .324 + .32 * dawn, -1.));
        if (f.perth) {
            sun = glm::normalize(F(-.685, .291, -1.));
            if (f.paris && light != 2)
                sun = glm::normalize(light ? F(-.93f, .48f, .64f) : F(-.32f, .92f, .77f));
            city.prepare();
        }
        W = w;
        H = h;
        if ((wet || hit) && menu == 2)
            camera = 0;
        bool reverseZ = f.perth && clipControl;
        cam.aim(f.a, t, float(w) / h, menu == 1, camera, look, wet, f.perth, f.mode, f.paris, reverseZ, hit,
                f.acro, gpsMount ? &f.c : nullptr);
        double elapsed = f.streetTime() + (hit ? hit.time : 0.);
        F2 climate = f.paris ? parisForecast(weather, elapsed) : F2(0);
        if (f.perth) {
            ParisMoment frame{cam.eye, cam.dir, elapsed, climate, quality, f.rush.inGallery(), f.paris};
            frame.drone = f.streetDrone();
            frame.light = f.actorLight;
            frame.variableWeather = weather == 3;
            animation.begin(frame);
        }
        if (f.perth) {
            using Clock = std::chrono::steady_clock;
            using Ms = std::chrono::duration<double, std::milli>;
            auto start = Clock::now();
            city.metro.stream(cam.eye, quality);
            auto geometry = Clock::now();
            auto &surfaces = city.surfaces;
            if (quality && surfaces.enabled)
                surfaces.update(cam.eye, f.paris, f.paris && quality == 2);
            else {
                surfaces.clearMargin();
                surfaces.hits = surfaces.misses = surfaces.copies = 0;
            }
            auto tiles = Clock::now();
            city.updateShadows(cam.eye, sun, quality);
            auto end = Clock::now();
            // Host intervals include GL submission and can overlap GPU timing.
            streamStats = {Ms(end - start).count(),
                           city.metro.uploaded,
                           surfaces.hits,
                           surfaces.misses,
                           city.metro.warmed,
                           city.metro.reused,
                           false,
                           surfaces.copies,
                           Ms(geometry - start).count(),
                           Ms(tiles - geometry).count(),
                           Ms(end - tiles).count()};
        }
        if(f.perth) animation.prepare(city);
        if (wet && cam.fpv && wet.time > wet.event->lens + .18) {
            temporal.invalidate();
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, W, H);
            glDisable(GL_DEPTH_TEST);
            glBindVertexArray(empty);
            throughWater(wet);
            return;
        }
        const bool still = camera == 3;
        const bool courseVisible = !still || cam.photo.composition == 0;
        const bool droneVisible =
            !cam.fpv && (!still || cam.photo.composition != 2) && (!wet || f.a.p.y > -.31);
        float resolution = still ? (f.perth && quality == 2 ? std::max(1.f, scale) : 1.f) : scale;
        GLenum depthFormat = reverseZ ? GL_DEPTH_COMPONENT32F : GL_DEPTH_COMPONENT24;
        scene.resize(max(64, int(W * resolution)), max(64, int(H * resolution)), format, depthFormat);
        bool premium = f.perth && quality == 2;
        if (f.paris && premium)
            parisPasses.update(resolution);
        else
            parisPasses = {};
        bool msaa = premium && (f.paris ? parisPasses.msaa : resolution >= .80f);
        bool contacts = premium && (f.paris ? parisPasses.contacts : resolution >= .85f);
        bool fullMirror = f.paris ? parisPasses.mirror : resolution >= 1.f;
        bool antialias = false;
        float mirrorScale = (premium && (resolution > 1.001f || (light && fullMirror))) ? 1.f
                            : contacts || (light && !f.perth)                           ? .75f
                            : quality == 2                                              ? .5f
                                                                                        : 1.f / 3.f;
        if (premium && economyMirror && !still)
            mirrorScale = std::min(mirrorScale, .75f);
        refl.resize(max(48, int(scene.w * mirrorScale)), max(48, int(scene.h * mirrorScale)), format,
                    depthFormat);
        if (quality)
            fog.resize(scene.w / 3, scene.h / 3);
        if (quality == 2)
            halo.resize(scene.w / 4, scene.h / 4, format);
        if (light) {
            if (!diffuseGlow.id)
                diffuseGlow.make(screenVs, blurFs);
            blur.resize(halo.w, halo.h, format);
            if (f.perth)
                streamStats.lamps = city.illuminate(cam.eye);
        }
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        auto &world = quality == 2 && !f.perth ? detailed : standard;
        if (quality == 2 && !f.perth) {
            if (!detailed.id)
                detailed.make(worldVs, std::string(commonFs) + "const bool detailed=true;\n" + quayLightFs +
                                           ik::water::surfaceGLSL + airlightGLSL + worldFs);
            daylight.update(dawn, courseVisible, stationsMesh, props, pines, blocks);
        }
        // Only the two camera passes use reversed depth. Shadow maps keep the
        // conventional clip range and GL_LESS, including on the following frame.
        if (reverseZ) {
            glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);
            glClearDepth(0.);
            glDepthFunc(GL_GREATER);
        }
        const auto plants = vegetation::sample(f, !wet && !hit && (!still || droneVisible));
        for (int pass = 1; pass >= 0; --pass) {
            auto &out = pass ? refl : scene;
            out.bind();
            if (!pass && msaa)
                antialias = city.aa.begin(out);
            M mirror = glm::scale(M(1), F(1, -1, 1));
            M vp = pass ? cam.vp * mirror : cam.vp;
            F eye = cam.eye;
            if (pass)
                eye.y = -eye.y;
            bindTexture(noiseTex, 2);
            auto uniforms = [&](Shader &s) {
                s.use();
                s.set("eye", eye);
                s.set("solar", sun);
                s.set("lighting", light);
                s.set("time", t);
                s.set("dawn", dawn);
                s.set("cloud", .87f + .13f * sinf(.088f * t));
                s.set("grain", 2);
                s.set("aircraft", F(f.a.p));
                plants.apply(s);
            };
            glEnable(GL_DEPTH_TEST);
            uniforms(world);
            world.set("model", M(1));
            world.set("phantom", 0);
            world.set("vehicle", 0);
            world.set("vp", vp);
            world.set("opacity", 1.f);
            world.set("progress", f.passed);
            world.set("gates", int(courseVisible && !f.perth));
            world.set("pixel", F2(1.f / out.w, 1.f / out.h));
            bindTexture(pass ? 0 : refl.tex, 1);
            world.set("mirror", 1);
            bindTexture(pass ? 0 : refl.z, 7);
            world.set("mirrorDepth", 7);
            bindTexture(shade, 3);
            world.set("shadow", 3);
            bindTexture(quality == 2 ? daylight.trees : spruce, 6);
            world.set("solarDepth", 8);
            if (quality == 2) {
                bindTexture(premium ? city.depth : daylight.depth, 8);
                world.set("sunVP", premium ? city.lightVP : daylight.vp);
            }
            world.set("spruce", 6);
            world.set("grade", quality);
            world.set("river", premium ? 2 : int(f.perth));
            world.set("seine", int(f.paris));
            world.set("climate",climate);
            if (!pass) {
                const bool blowing = !wet && !hit && (!still || droneVisible);
                const auto wash = blowing ? ik::water::wash(f) : ik::water::Wash{};
                // A fixed 1/120 s shutter keeps fast flybys independent of frame rate.
                const float exposure = still || cam.menu ? 0.f : std::min(.15f, float(horiz(f.a.v)) / 120.f);
                world.set("mirrorParams", F2(cam.depthDifferenceScale, exposure));
                glUniform4fv(world.loc("rotorJet"), 1, glm::value_ptr(wash.jet));
                glUniform4fv(world.loc("rotorMotion"), 1, glm::value_ptr(wash.motion));
                world.set("waterBody", f.paris ? F(.076f, .156f, .149f)
                                       : f.perth ? F(.039f, .177f, .217f)
                                                 : F(.029f, .212f, .224f));
            }
            if(f.paris) animation.river(world);
            else world.set("wakeCount",0);
            world.set("quayLights", 5);
            world.set("lampOrigin", city.lampOrigin);
            F rightAxis = glm::normalize(glm::cross(cam.dir, cam.vertical));
            F2 projected = F2(rightAxis.y, glm::cross(rightAxis, cam.dir).y);
            world.set("rippleUp", projected / max(.3f, glm::length(projected)));
            if (light && f.perth)
                bindTexture(city.lamps, 5);
            if (wet) {
                F origin = F(wet.event->origin);
                F drift = F(wet.event->at(.11).p) - origin;
                world.set("strike", F(origin.x, origin.z, wet.front()));
                world.set("flow", F(drift.x, drift.z, wet.event->intensity));
            } else
                world.set("strike", F(0, 0, -1));
            if (f.perth) {
                if (f.paris && climate.x + climate.y > 0) {
                    bindTexture(animation.shelter.depth, 0);
                    city.shelterOrigin = animation.shelter.anchor;
                }
                terrainTriangles[pass] =
                    city.draw(vp, eye, sun, pass, quality, resolution, t,
                              still && !droneVisible ? F(0, -100, 0) : F(f.a.p), plants,
                              Flight::flatForward(f.a.q), elapsed, light, antialias, climate);
                if (f.perth)
                    terrainTriangles[pass] += animation.draw(city, vp, eye, sun, light, pass);
                world.use();
                world.set("model", glm::translate(M(1), F(f.port() - start)));
                if (pass)
                    glEnable(GL_CLIP_DISTANCE0);
                city.pier.draw();
                glDisable(GL_CLIP_DISTANCE0);
                world.set("model", M(1));
                if (!pass) {
                    world.set("model",
                              glm::scale(glm::translate(M(1), F(eye.x, 0, eye.z)), F(2.6f, 1, 2.6f)));
                    water.draw();
                    world.set("model", M(1));
                }
            } else {
                // Le plan du lac masque le relief immergé avant le calcul des matériaux.
                if (pass || cam.eye.y > .1f)
                    glEnable(GL_CLIP_DISTANCE0);
                terrainTriangles[pass] = (pass || quality == 0 ? farland : landscape).draw(vp);
                if (!pass)
                    glDisable(GL_CLIP_DISTANCE0);
                for (auto &b : blocks) {
                    F r = b.center - eye;
                    float d = glm::length(r);
                    if (d > (pass ? 350 : quality == 0 ? 355 : 620) || glm::dot(r, cam.dir) < .36f * d - 105)
                        continue;
                    int count = b.size;
                    if (d > 230 || pass)
                        count = (count / 24) * 12;
                    if (d > 350)
                        count = (count / 24) * 12;
                    if (count)
                        pines.draw(b.first, count);
                }
                if (courseVisible)
                    props.draw();
                stationsMesh.draw();
                if (pass)
                    glDisable(GL_CLIP_DISTANCE0);
                else {
                    water.draw();
                    if (quality && (abs(eye.x) > 10 || eye.z > 0 || eye.y > 12))
                        meadow.draw();
                }
            }
            // Les nuages ne sont évalués que dans les pixels restés au plan lointain.
            glDepthFunc(GL_EQUAL);
            if (reverseZ)
                glDepthRange(0., 0.);
            glDepthMask(GL_FALSE);
            glBindVertexArray(empty);
            auto &background = f.perth ? city.horizon : sky;
            uniforms(background);
            if (f.perth) {
                background.set("clouds", 11);
                background.set("paris", int(city.paris));
                background.set("climate", climate);
                background.set("skyTime", float(35. * sin(elapsed / 35.)));
            }
            background.set("invView",
                           f.perth ? (pass ? mirror * cam.skyRays : cam.skyRays) : glm::inverse(vp));
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glDepthMask(GL_TRUE);
            if (reverseZ)
                glDepthRange(0., 1.);
            glDepthFunc(reverseZ ? GL_GREATER : GL_LESS);
            if (pass) {
                if (light && droneVisible && f.a.p.y > .05 && f.a.p.y < 55.) {
                    world.use();
                    world.set("vehicle", 1);
                    world.set("model", cam.model);
                    glEnable(GL_CLIP_DISTANCE0);
                    drone.draw();
                    glDisable(GL_CLIP_DISTANCE0);
                }
                if (f.paris)
                    terrainTriangles[pass] += city.drawTransparent(pass, quality, resolution);
                continue;
            }
            world.use();
            if (phantom && menu == 0 && glm::distance(cam.eye, F(ghost.p)) > .32f) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                world.set("phantom", 1);
                world.set("model", glm::translate(M(1), F(ghost.p)) * glm::mat4_cast(glm::quat(ghost.q)));
                drone.draw();
                world.set("phantom", 0);
                glDisable(GL_BLEND);
            }
            if (droneVisible) {
                world.set("vehicle", 1);
                world.set("model", cam.model);
                drone.draw();
                bool spin = menu == 1 || f.a.rpm > 400;
                if (spin) {
                    glEnable(GL_BLEND);
                    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                    glDepthMask(GL_FALSE);
                    world.set("opacity", menu == 1 ? .59f : .32f);
                }
                for (int i = 0; i < 4; i++) {
                    float arm = hit ? hit.event->arm : f.c.arm;
                    F p((i == 0 || i == 3) ? -arm : arm, .019, i < 2 ? -arm : arm);
                    M root = glm::translate(cam.model, p);
                    for (int j = 0; j < (spin ? (menu == 1 ? 3 : 6) : 1); j++) {
                        float r = (i % 2 ? 1.f : -1.f) * ((spin ? t * (menu == 1 ? 12.f : 48.f) : 0) +
                                                          i * .76f + j * (menu == 1 ? .094f : .325f));
                        world.set("model", glm::rotate(root, r, U));
                        blades.draw();
                    }
                }
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
            if (f.paris)
                terrainTriangles[pass] += city.drawTransparent(pass, quality, resolution);
        }
        if (hit && menu == 0) {
            fragments.draw(hit, quality, cam.eye, glm::normalize(glm::cross(cam.dir, cam.vertical)), cam.vp,
                           light == 2 ? .14f : 1.f);
        } else if (wet && menu == 0) {
            sheets.use();
            sheets.set("vp", cam.vp);
            sheets.set("time", float(wet.time));
            sheets.set("grain", 2);
            plume.build(wet, quality, cam.eye, glm::normalize(glm::cross(cam.dir, cam.vertical)));
            plume.draw();
        } else if (menu == 0 && !still && !f.perth)
            particles(f, t);
        if (f.paris && !wet && !hit)
            animation.precipitate(cam, scene.h, light);
        if (antialias)
            city.aa.resolve(scene);
        if (reverseZ) {
            glClipControl(GL_LOWER_LEFT, GL_NEGATIVE_ONE_TO_ONE);
            glClearDepth(1.);
            glDepthFunc(GL_LESS);
        }
        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(empty);
        const bool temporalView = contacts && antialias && (cam.fpv || camera == 0) && !menu && !wet && !hit;
        GLuint resolved = temporal.resolve(scene, cam, t, light, f.paris, reverseZ, temporalView, f.c.arm);
        bindTexture(scene.z, 4);
        if (quality && !f.perth) {
            fog.bind();
            mist.use();
            mist.set("eye", cam.eye);
            mist.set("solar", sun);
            mist.set("time", t);
            mist.set("grain", 2);
            mist.set("depth", 4);
            mist.set("cloud", .75f + .25f * sinf(.038f * t));
            mist.set("steps", quality == 1 ? 7 : 14);
            mist.set("invView", glm::inverse(cam.vp));
            glDrawArrays(GL_TRIANGLES, 0, 3);
            bindTexture(fog.tex, 5);
        }
        auto l = cam.vp * glm::vec4(sun, 0);
        F2 sunuv = l.w > 0 && climate.x+climate.y<.5f ? F2(l) * .5f / l.w + F2(.5f) : F2(-10);
        if (quality == 2) {
            halo.bind();
            glow.use();
            bindTexture(scene.tex);
            glow.set("scene", 0);
            glow.set("depth", 4);
            glow.set("reverseZ", int(reverseZ));
            glow.set("lighting", light);
            glow.set("sunuv", sunuv);
            glow.set("pixel", F2(1.f / scene.w, 1.f / scene.h));
            glDrawArrays(GL_TRIANGLES, 0, 3);
            if (light) {
                diffuseGlow.use();
                diffuseGlow.set("image", 0);
                for (int i = 0; i < 2; ++i) {
                    (i ? halo : blur).bind();
                    bindTexture(i ? blur.tex : halo.tex);
                    diffuseGlow.set("offsetUV", i ? F2(0, 1.f / halo.h) : F2(1.f / halo.w, 0));
                    glDrawArrays(GL_TRIANGLES, 0, 3);
                }
            }
            bindTexture(halo.tex, 7);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, W, H);
        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(empty);
        post.use();
        bindTexture(scene.tex, 3);
        post.set("unfiltered", 3);
        bindTexture(resolved);
        post.set("scene", 0);
        post.set("depth", 4);
        post.set("reverseZ", int(reverseZ));
        post.set("fog", 5);
        post.set("volumetric", f.perth ? -quality : quality);
        post.set("lighting", light);
        post.set("focus", quality && !wet ? (menu == 1 ? .56f
                                             : (camera == 2 || (still && droneVisible && cam.photo.shallow))
                                                 ? glm::distance(cam.eye, F(f.a.p))
                                                 : 0.f)
                                          : 0.f);
        post.set("menu", menu);
        post.set("fpv", int(cam.fpv));
        F strike(0);
        if (hit && cam.fpv)
            strike = F(hit.time, hit.event->intensity * (hit.event->soft ? .44 : 1.),
                       glm::dot(hit.event->normal, hit.event->poses.front().q * right) > 0 ? -1.f : 1.f);
        post.set("impactFX", strike);
        post.set("farClip", f.perth ? 5900.f : 3100.f);
        post.set("contactShading", int(contacts));
        post.set("projection", F2(float(w) / h, 1.f) * tanf(glm::radians(cam.fov) * .5f));
        post.set("pixel", F2(1.f / scene.w, 1.f / scene.h));
        post.set("sunuv", sunuv);
        post.set("halo", 7);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        if (wet && cam.fpv)
            throughWater(wet);
    }
    void throughWater(WaterView wet) {
        glDisable(GL_BLEND);
        lens.use();
        bindTexture(scene.tex);
        bindTexture(noiseTex, 2);
        lens.set("image", 0);
        lens.set("grain", 2);
        F right = glm::normalize(glm::cross(cam.dir, cam.vertical));
        lens.set("lateral", right);
        lens.set("forward", cam.dir);
        lens.set("vertical", glm::cross(right, cam.dir));
        lens.set("solar", sun);
        lens.set("power", float(wet.event->intensity));
        lens.set("time", float(wet.time));
        float age = float(wet.time - wet.event->lens);
        lens.set("age", age);
        Pose pose = wet.pose();
        float depth = float((pose.p + pose.q * V(0, .012, -.101)).y);
        lens.set("depth", min(depth, -age * 1.35f));
        lens.set("aspect", float(W) / H);
        if (age < .18f) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glDisable(GL_BLEND);
    }
};
} // namespace ik
