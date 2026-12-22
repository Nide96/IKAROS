#pragma once
#include "resources.hpp"
#include "mesh.hpp"
namespace ik {
inline Mesh airframe() {
    static_assert(sizeof(Vertex) == 40);
    std::ifstream in(resource("assets/IK04.mesh"), std::ios::binary);
    if (!in) {
        std::cerr << "IK04.mesh absent, châssis simplifié\n";
        return frame();
    }
    char header[4];
    uint32_t nv = 0, ni = 0;
    in.read(header, 4);
    in.read((char *)&nv, 4);
    in.read((char *)&ni, 4);
    if (!in || memcmp(header, "IK02", 4) || !nv || nv > 200000 || !ni || ni % 3 || ni > 600000)
        throw std::runtime_error("En-tête IK04");
    Mesh m;
    m.v.resize(nv);
    m.idx.resize(ni);
    in.read((char *)m.v.data(), nv * sizeof(Vertex));
    in.read((char *)m.idx.data(), ni * sizeof(unsigned));
    if (!in || *std::max_element(m.idx.begin(), m.idx.end()) >= nv)
        throw std::runtime_error("Géométrie IK04");
    std::cout << "IK04 Blender • " << ni / 3 << " triangles\n";
    return m;
}
constexpr int alpineDetail = 224;
// Sample the same diagonal as mountain(). The analytic landscape can be
// several centimetres above or below the triangle under a single blade.
inline float grassFloor(const Mesh &mountain, float x, float z) {
    constexpr int side = 2 * alpineDetail + 1;
    auto cell = [&](int stride, int axis, float coordinate) {
        int lo = 0, hi = side - 1;
        while (lo + 1 < hi) {
            int mid = (lo + hi) / 2;
            if (mountain.v[mid * stride].p[axis] < coordinate)
                lo = mid;
            else
                hi = mid;
        }
        return lo;
    };
    int index = cell(1, 0, x) + side * cell(side, 2, z);
    F a = mountain.v[index].p, c = mountain.v[index + side + 1].p;
    float u = (x - a.x) / (c.x - a.x), v = (z - a.z) / (c.z - a.z);
    float edge = mountain.v[index + (v > u ? side : 1)].p.y;
    return a.y * (1.f - max(u, v)) + edge * abs(v - u) + c.y * min(u, v);
}
inline Mesh grass(const Mesh &mountain) {
    Mesh m;
    for (int i = 1; i < 12500; i++) {
        float x = (unit(33 * i) - .5) * 230, z = 26 - 238 * unit(i * 123);
        float h = grassFloor(mountain, x, z);
        if (h < .24 || h > 15)
            continue;
        float len = .12f + .22f * float(unit(51 * i));
        F tint = glm::mix(F(.14, .28, .067), F(.51, .49, .136), float(unit(17 * i)));
        for (int j = 0; j < 9; ++j) {
            unsigned seed = 43 * i + j;
            F out = radial(float(j * 2.4 + unit(i) * 6.28));
            F root = F(x, 0, z) + out * float(.027 + .103 * unit(seed));
            root.y = grassFloor(mountain, root.x, root.z);
            F halfWidth = radial(float(6.28 * unit(seed + 11))) * float(.006 + .007 * unit(seed + 12));
            float length = len * float(.65 + .35 * unit(seed + 13));
            float flex = length / .32f;
            F lean = out * (length * float(.17 + .53 * unit(seed + 14)));
            F color = tint * float(.75 + .47 * unit(seed + 15));
            F mid = root + .61f * length * U + .22f * lean;
            // Base, flexible knee and tip carry different wind weights.
            unsigned base = unsigned(m.v.size());
            for (float s : {-1.f, 1.f}) {
                F foot = root + s * halfWidth;
                foot.y = grassFloor(mountain, foot.x, foot.z) - .009f;
                m.add(foot, F(0), .45f * color, 7);
            }
            for (float s : {-1.f, 1.f})
                m.add(mid + s * .69f * halfWidth, {0, .35f * flex, 0}, color * .85f, 7);
            m.add(root + length * U + lean, {0, flex, 0}, color * 1.24f, 7);
            m.face(base, base + 1, base + 2);
            m.face(base + 2, base + 1, base + 3);
            m.face(base + 2, base + 3, base + 4);
        }
    }
    return m;
}
struct DustPoint {
    F pos, color;
    float diameter, kind;
};
constexpr char dustVs[] = R"GL(#version 330 core
layout(location=0)in vec3 p;
layout(location=1)in vec3 c;
layout(location=2)in float diameter;
layout(location=3)in float kind;
uniform mat4 vp;
uniform float height;
out vec3 tint;flat out int effect;
void main(){
 gl_Position=vp*vec4(p,1.);
 gl_PointSize=clamp(height*diameter/max(.02,gl_Position.w),1.6,34.);
 tint=c;effect=int(kind);
}
)GL";
constexpr char dustFs[] = R"GL(#version 330 core
in vec3 tint;flat in int effect;out vec4 color;
void main(){
 vec2 d=gl_PointCoord*2.-1.;
 float r=length(d);
 if(effect==2)r=length(vec2(d.x+d.y*.39,d.y*1.62));
 if(r>1.)discard;
 float a=effect==0?(1.-smoothstep(0.,1.,r))*.31:effect==2?.77:.22*(1.-r)+.77*(1.-smoothstep(.15,.43,r));
 color=vec4(tint,a);
}
)GL";
constexpr char fogFs[] = R"GL(
in vec2 uv;
out vec4 color;
uniform mat4 invView;
uniform sampler2D depth;
uniform int steps;
void main(){
 float z=texture(depth,uv).r;
 vec4 endp=invView*vec4(uv*2.-1.,z*2.-1.,1.);
 vec3 path=endp.xyz/endp.w-eye;
 float farT=min(720.,length(path));
 vec3 ray=normalize(path);
 float cost=max(0.,dot(ray,solar));
 float trans=1.;
 vec3 lit=vec3(0.);
 // Concentrer les échantillons sur la couche de brume qui s'étend de -26 à 96 m.
 float entry=0.;
 if(abs(ray.y)>.0001){
    vec2 h=(vec2(-26.,96.)-eye.y)/ray.y;
    entry=clamp(min(h.x,h.y),0.,farT);
    farT=clamp(max(h.x,h.y),entry,farT);
 }
 float stride=(farT-entry)/float(steps);
 float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
 for(int i=0;i<16;++i){
  if(i>=steps)break;
  vec3 p=eye+ray*(entry+(float(i)+.44+.12*jitter)*stride);
  float mask=1.-smoothstep(12.,61.,abs(p.y-35.));
  vec2 q=vec2(p.x*.008,p.z*.015)+vec2(time*.022,-time*.016);
  float n=.66*textureLod(grain,q*.00390625,0.).x+.34*textureLod(grain,(q*3.+p.y*.015)*.00390625,0.).x;
  float bank=mask*smoothstep(.35,.8,n)*cloud;
  float shadow=textureLod(grain,(p.xz-solar.xz*p.y/solar.y)*.000062+time*.00008,0.).r;
  float sunlit=smoothstep(.28,.65,shadow);
  float a=1.-exp(-stride*(.00014+bank*.0044));
  vec3 haze=mix(vec3(.50,.62,.71),vec3(1.,.80,.61),.3+.64*sunlit);
  haze+=vec3(.92,.56,.25)*sunlit*pow(cost,12.)*.72;
  lit+=trans*a*haze;
  trans*=1.-a;
 }
 color=vec4(lit,1.-trans);
}
)GL";
} // namespace ik
