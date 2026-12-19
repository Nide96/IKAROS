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
inline Mesh grass() {
    Mesh m;
    for (int i = 1; i < 12500; i++) {
        float x = (unit(33 * i) - .5) * 230, z = 26 - 238 * unit(i * 123);
        float h = height(x, z);
        if (h < .24 || h > 15)
            continue;
        float len = .12 + .22 * unit(51 * i);
        F p(x, h - .087, z);
        for (int j = 0; j < 3; j++) {
            F side = radial(float(j * 1.1 + unit(i) * 6));
            F color = glm::mix(F(.14, .22, .115), F(.74, .59, .22), float(unit(17 * i + j)));
            int base = m.add(p - .043f * side, {0, 0, 0}, color * .48f, 7);
            m.add(p + .043f * side, {0, 0, 0}, color * .48f, 7);
            m.add(p + U * len + .13f * side, {0, 1, 0}, color, 7);
            m.face(base, base + 1, base + 2);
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
