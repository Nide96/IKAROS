#pragma once
namespace ik {
// Accumulate the four resolved MSAA samples in linear space before the lens,
// reflections and HUD. Motion supplies subpixel offsets without shaking the
// projection (or the reticle) while the drone is hovering.
constexpr char temporalFs[] = R"GL(#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D presentImage, previousImage, depth;
uniform mat4 previousClip;
uniform vec2 pixel;
uniform int reuse, reverseZ;
uniform float nearPlane;
uniform int chase;
uniform vec4 hullNow, hullThen;
float outsideHull(vec2 pos,vec4 rect){
    vec2 gap=max(rect.xy-pos,pos-rect.zw);
    return max(gap.x,gap.y);
}
void main(){
    ivec2 at=ivec2(gl_FragCoord.xy);
    float z=texelFetch(depth,at,0).r, ratio=nearPlane/5900.;
    float d=nearPlane/(reverseZ!=0 ? ratio+z*(1.-ratio) : 1.-z*(1.-ratio));
    vec3 now=texelFetch(presentImage,at,0).rgb;
    // Alpha holds linear eye depth. The material mask stays on the MSAA resolve.
    color=vec4(now,d);
    if(reuse==0) return;
    vec4 clip=previousClip*vec4((uv*2.-1.)*d,d,1.);
    if(clip.w<=nearPlane) return;
    vec2 p=clip.xy*(.5/clip.w)+.5;
    if(any(greaterThan(abs(p-.5),.5-.5*pixel))) return;
    vec2 travel=(p-uv)/pixel;
    float speed2=dot(travel,travel);
    if(speed2>=2304.) return;
    // The rotors blend over the scenery without writing depth. Reject both
    // their current footprint and the one we could resample after a turn.
    float visibility=1.;
    if(chase!=0){
        float margin=min(outsideHull(gl_FragCoord.xy,hullNow),
                         outsideHull(gl_FragCoord.xy+travel,hullThen));
        if(margin<=2.) return;
        visibility=smoothstep(2.,10.,margin);
    }
    vec4 past=textureLod(previousImage,p,0.);
    // Occluders and newly exposed surfaces must use this frame only.
    float error=abs(past.a-clip.w);
    float limit=.018+.014*clip.w;
    if(error>=limit) return;
    vec3 a=textureLodOffset(presentImage,uv,0.,ivec2(1,0)).rgb;
    vec3 b=textureLodOffset(presentImage,uv,0.,ivec2(-1,0)).rgb;
    vec3 c=textureLodOffset(presentImage,uv,0.,ivec2(0,1)).rgb;
    vec3 e=textureLodOffset(presentImage,uv,0.,ivec2(0,-1)).rgb;
    vec3 lo=min(now,min(min(a,b),min(c,e)));
    vec3 hi=max(now,max(max(a,b),max(c,e)));
    // No per-object velocities. Limit trails from cars, glints and moving
    // water both with a neighbourhood bound and a colour-change rejection.
    vec3 delta=abs(now-past.rgb);
    float change=max(delta.x,max(delta.y,delta.z));
    float weight=.73*(1.-smoothstep(.25*limit,limit,error))*visibility;
    weight*=1.-smoothstep(.10,.43,change);
    weight*=1.-smoothstep(2.,48.,sqrt(speed2));
    // Bilinear reprojection softens only the axes that land between texels.
    // Recover a fraction of that loss, bounded by the current neighbourhood.
    // An integer displacement (including hovering) needs no compensation.
    vec2 fraction=fract(travel);
    vec2 loss=fraction*(1.-fraction);
    vec3 detail=loss.x*(2.*now-a-b)+loss.y*(2.*now-c-e);
    color.rgb=clamp(mix(now,clamp(past.rgb,lo,hi),weight)+.29*weight*detail,lo,hi);
}
)GL";

struct TemporalAA {
    struct Frame {
        F eye{}, dir{}, up{};
        M vp{1};
        float time = 0, fov = 0;
        int light = 0;
        bool paris = false, reverse = false, fpv = false;
        glm::vec4 hull{0.f};

        bool follows(const Frame &old) const {
            return fpv == old.fpv && paris == old.paris && light == old.light && reverse == old.reverse &&
                   time >= old.time && time - old.time <= .20f && std::abs(fov - old.fov) < 5.f &&
                   glm::distance(eye, old.eye) < 6.f && glm::dot(dir, old.dir) > .95f &&
                   glm::dot(up, old.up) > .95f;
        }
    } last, prior;
    Shader shader;
    GLuint fbo = 0, image[2]{};
    int width = 0, height = 0, write = 0;
    bool enabled = true, active = false, reuse = false;
    unsigned long long accumulated = 0;
    void init() {
        const char *opt = std::getenv("IKAROS_TAA");
        enabled = !opt || std::strcmp(opt, "0") != 0;
        if (enabled)
            shader.make(screenVs, temporalFs);
    }
    void invalidate() { active = reuse = false; }

    // Project the whole swept rotor volume once per frame. IK04 (including
    // antenna and skids) fits in +/-141 mm horizontally and +/-80 mm vertically.
    // The tip radius of rotor() includes the blade's tangential offset.
    glm::vec4 chaseBounds(const Camera &cam, float arm) const {
        float r = std::max(.141f, arm + .066f);
        F2 size(width, height), lo(std::numeric_limits<float>::max()), hi(-lo);
        F relative = F(cam.model[3]) - cam.eye;
        for (int i = 0; i < 8; ++i) {
            F corner(i & 1 ? r : -r, i & 2 ? .08f : -.08f, i & 4 ? r : -r);
            F offset = relative + glm::mat3(cam.model) * corner;
            glm::vec4 clip = cam.vp * glm::vec4(offset, 0);
            if (clip.w <= .075f)
                return glm::vec4(F2(0), size); // camera pushed into the hull by a wall
            F2 screen = (.5f + F2(clip) * (.5f / clip.w)) * size;
            lo = glm::min(lo, screen);
            hi = glm::max(hi, screen);
        }
        return glm::vec4(lo, hi);
    }

    GLuint resolve(const Target &scene, const Camera &cam, float t, int light, bool paris, bool reverse,
                   bool eligible, float arm = .084f) {
        if (!enabled || !eligible) {
            invalidate();
            return scene.tex;
        }
        if (!fbo) {
            glGenFramebuffers(1, &fbo);
            glGenTextures(2, image);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        if (scene.w != width || scene.h != height) {
            invalidate();
            width = scene.w;
            height = scene.h;
            for (auto texture : image) {
                bindTexture(texture);
                sampling();
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
                if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                    enabled = false;
                    glBindFramebuffer(GL_FRAMEBUFFER, scene.fbo);
                    std::cerr << "TAA indisponible, conservation du MSAA\n";
                    return scene.tex;
                }
            }
        }
        Frame frame{cam.eye, cam.dir, cam.vertical, cam.vp, t, cam.fov, light, paris, reverse, cam.fpv};
        if (!cam.fpv)
            frame.hull = chaseBounds(cam, arm);
        // Rendering a frozen instant twice must sample the same predecessor,
        // not recursively filter a paused image. Still render the current scene.
        bool repeat = active && t == last.time && frame.vp == last.vp && frame.eye == last.eye &&
                      light == last.light && paris == last.paris && reverse == last.reverse &&
                      cam.fpv == last.fpv && frame.hull == last.hull;
        if (!repeat) {
            prior = last;
            reuse = active && frame.follows(prior);
            write ^= 1;
            last = frame;
        }
        active = true;
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, image[write], 0);
        glViewport(0, 0, width, height);
        bindTexture(scene.tex);
        bindTexture(image[1 - write], 1);
        bindTexture(scene.z, 4);
        shader.use();
        shader.set("presentImage", 0);
        shader.set("previousImage", 1);
        shader.set("depth", 4);
        shader.set("nearPlane", cam.fpv ? .038f : .075f);
        shader.set("reverseZ", int(reverse));
        shader.set("pixel", F2(1.f / width, 1.f / height));
        shader.set("reuse", int(reuse));
        if (reuse) {
            shader.set("chase", int(!cam.fpv));
            if (!cam.fpv) {
                glUniform4fv(shader.loc("hullNow"), 1, glm::value_ptr(frame.hull));
                glUniform4fv(shader.loc("hullThen"), 1, glm::value_ptr(prior.hull));
            }
            // Previous projection in a local basis. Do not invert a combined
            // VP with a 38 mm near plane and kilometre-scale translation.
            M rotation = prior.vp;
            rotation[3] = glm::vec4(0);
            M clip = rotation * cam.skyRays;
            clip[3] = rotation * glm::vec4(cam.eye - prior.eye, 0);
            shader.set("previousClip", clip);
            ++accumulated;
        }
        glDrawArrays(GL_TRIANGLES, 0, 3);
        return image[write];
    }
};
} // namespace ik
