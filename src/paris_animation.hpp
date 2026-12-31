#pragma once
#include "paris_life.hpp"
namespace ik {
constexpr char parisActorVs[] = R"GL(#version 330 core
layout(location=0) in vec3 localPos;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 tint;
layout(location=3) in float kind;
layout(location=4) in vec4 pivot;
layout(location=5) in vec4 axis;
uniform mat4 vp;
uniform int crowds;
uniform vec3 eye;
out vec3 pos,n,c;
out vec4 seat;
// Opaque tinted windows. Project the eye ray onto the nearer seat row in
// local metres. Keep the denominator for perspective-correct interpolation.
vec4 seatProjection(float tag,vec3 p,vec3 camera) {
    bool side=tag==1.25 || tag==1.4375;
    bool high=tag>1.3;
    if(side) {
        p=p.zyx;
        camera=camera.zyx;
    }
    float plane=side?sign(p.z)*.4:(p.z>0.?(high?.83:.25):(high?-1.31:-.91));
    float z=(camera.z-p.z)*sign(p.z);
    vec2 uv=(p.xy*(camera.z-plane)+camera.xy*(plane-p.z))*sign(p.z);
    if(side) uv.x+=(high?.24:.33)*z;
    uv.y-=z*(high?.408:.294);
    return vec4(uv,z,side?(high?1.07:.58):.4);
}
flat out int surface;
flat out float stopLight;
flat out float roadFade;
void main(){
    surface=int(kind+.5);
    c=tint;pos=localPos;n=normal;
    stopLight=0.;
    roadFade=0.;
    seat=vec4(0.);
    if (crowds==0) {
        roadFade=max(0.,-pivot.w);
        vec3 side=vec3(axis.z,0.,-axis.x);
        mat3 basis=mat3(side,vec3(0.,1.,0.),axis.xyz);
        if(surface==1 && kind>1.) {
            vec3 delta=eye-pivot.xyz;
            float z=dot(delta.xz,axis.xz);
            seat=seatProjection(kind,pos,vec3(dot(delta,side),delta.y-axis.y*z,z));
        }
        int code=int(max(0.,pivot.w)*.15915494309);
        if(surface==6||surface==7){
           bool vintage=kind==6.25 || kind==7.25;
           vec2 hub=vec2(-.47,(surface==6?1.:-1.)*(vintage?1.20:1.29));
           float r=cos(pivot.w),s=sin(pivot.w);
           mat2 wheel=mat2(r,s,-s,r);
           pos.yz=hub+wheel*(pos.yz-hub);
           n.yz=wheel*n.yz;
           if(surface==6 && code>=2) {
               float yaw=.01*float((code-2)%25-12);
               float c=cos(yaw),sine=sin(yaw);
               mat2 steering=mat2(c,-sine,sine,c);
               vec2 axle=vec2(sign(pos.x)*(vintage?.63:.8475),hub.y);
               pos.xz=axle+steering*(pos.xz-axle);
               n.xz=steering*n.xz;
           }
        }
        pos=pivot.xyz+basis*pos;
        n=vec3(side*n.x+vec3(0.,1.,0.)*n.y+vec3(axis.x,0.,axis.z)*(n.z-axis.y*n.y));
        stopLight=axis.w;
        if(kind==2.25) {
            bool on=code>=27 && (code>=52)==(localPos.x>0.);
            surface=3;
            if(stopLight>=0.) stopLight=on?1.:0.;
            c*=on?.94:.14;
        } else if(kind==3.25)
            c*=mix(.12,1.,smoothstep(.06,.68,stopLight));
    }
    gl_ClipDistance[0]=pos.y+.01;
    gl_Position=vp*vec4(pos,1.);
}
)GL";
constexpr char parisActorFs[] = R"GL(
in vec3 pos,n,c;
in vec4 seat;
// Dark fabric behind the glass. Both rows fade to the ordinary tinted
// material before their projected size is too small to resolve.
float upholstery(vec4 seat) {
    vec2 p=seat.xy/max(.04,seat.z);
    vec2 q=vec2(abs(abs(p.x)-seat.w),p.y);
    // Keep headrest widths in metres even as the row spacing changes.
    vec2 pad=max(vec2(q.x,abs(q.y-.05))-vec2(.064,.046),vec2(0.));
    float rest=1.-smoothstep(.00045,.0041,dot(pad,pad));
    float shoulder=1.-smoothstep(.17,.254,q.x+1.8*max(0.,q.y+.12));
    return max(shoulder,rest);
}
flat in int surface;
flat in float stopLight;
flat in float roadFade;
out vec4 color;
uniform sampler2DShadow shade;
uniform mat4 lightVP;
uniform int shaded;
void main(){
    if(roadFade>0. && roadFade>=fract(52.982*fract(dot(floor(gl_FragCoord.xy),vec2(.06711,.005837)))))
        discard;
    float dist=distance(eye,pos);
    vec3 v=(pos-eye)/max(.001,dist);
    vec3 h=normalize(n);
    if(dot(h,v)>0.)h=-h;
    vec3 q=(lightVP*vec4(pos+.12*h,1.)).xyz*.5+.5;
    float shadow=1.;
    if(shaded!=0&&max(abs(q.x-.5),abs(q.y-.5))<.49) {
        q.z-=.00016;
        if(lighting==2 && (surface==13 || surface==14)) {
            // Same dusk footprint as Vulkan on the wider 2280 x 960 m atlas.
            vec3 a=vec3(vec2(.42,.18)/vec2(2280.,960.),0.);
            vec3 b=vec3(vec2(-.18,.42)/vec2(2280.,960.),0.);
            shadow=.25*(texture(shade,q+a)+texture(shade,q-a)+texture(shade,q+b)+texture(shade,q-b));
        } else shadow=texture(shade,q);
    }
    float ndl=max(0.,dot(h,solar))*shadow;
    float rim=pow(1.-abs(dot(v,h)),3.);
    vec3 ray=reflect(v,h);
    float spec=pow(max(0.,dot(ray,solar)),72.)*shadow;
    float weather=climate.x+climate.y;
    float day=lighting==2?.48:1.;
    vec3 ambient=mix(vec3(.39,.375,.385),vec3(.65,.756,.89),.5+.5*h.y);
    vec3 rgb=c*(ambient+vec3(.77,.57,.35)*ndl*(1.-.84*weather));
    if(surface==8) {
        vec3 paint=c;
        if(abs(n.z)>1.5) {
            // Tuileries murals. The cone broadens towards the plinth.
            float x=mod(n.x+1.09,4.)-2.;
            float high=smoothstep(.32,4.27,n.y);
            float pool=exp2(-x*x*(.56+1.48*high));
            vec3 strip=n.z>0.?vec3(1.,.844,.63):vec3(.67,.872,1.);
            paint*=.86+strip*(.16+(.36+.51*high)*pool);
        }
        color=vec4(clamp(paint*(lighting==2?1.18:1.04),0.,1.),1.);
        return;
    }
    if(surface==1){
        vec3 reflected=atmosphere(ray);
        if(dist<43. && seat.z>.1){
            float contrast=(1.-smoothstep(27.,43.,dist))*smoothstep(.10,.27,seat.z);
            float fabric=contrast*upholstery(seat);
            rgb*=1.+.10*contrast-.45*fabric;
            reflected*=1.-.19*fabric*(1.-rim);
        }
        rgb=mix(rgb*.72,reflected,.21+.61*rim)+.82*spec*(1.-weather);
    }else if(surface==4 || surface==14){
        rgb=mix(rgb,atmosphere(ray),.14+.27*rim)+.67*spec*(1.-weather);
    }else if(surface==2||surface==3){
        if(stopLight<0.) rgb=rgb*.27+spec*.18*(1.-weather);
        else rgb=c*(surface==2?1.63:1.04+stopLight*1.1)/day;
    }else if(surface==5){
        // Figure::shadow interpolates an ellipse in the local walking frame.
        // Leave the ordinary upwards-facing vehicle shadows alone.
        float a=.34;
        if(abs(n.y+.6)<.001) {
            vec2 uv=n.xz*1.25;
            float radius=dot(uv,uv);
            vec2 feet=vec2(abs(uv.x)-.32,uv.y);
            a=.21*(1.-smoothstep(.0,.88,radius))+
              .26*(1.-smoothstep(.0,.29,dot(feet,feet)));
        }
        color=vec4(c,a);return;
    }else if(surface==0 || surface==13 || surface==15) {
        rgb+=.135*spec+.06*rim;
        rgb=mix(rgb,vec3(.8,.87,.94),climate.y*.45*smoothstep(.82,.99,h.y));
    }
    if(surface==12) {
        // Grain fixed to the stone. Fade the detail before undersampling.
        vec2 st=(pos.xz+pos.y*vec2(.781,.869))*45.;
        vec2 w=fwidth(st);
        float fine=1.-smoothstep(.26,1.27,max(w.x,w.y));
        vec2 cell=floor(st);
        vec3 p=fract(vec3(cell.xyx)*vec3(.1031,.1030,.0973));
        p+=dot(p,p.yzx+33.33);
        float speck=fract((p.x+p.y)*p.z);
        rgb*=1.+fine*(speck-.5)*.216;
    }
    rgb*=mix(vec3(.72,.79,1.),vec3(1.),day)*day;
    float fog=1.-exp(-dist*(.00068+weather*.00165));
    color=vec4(mix(rgb,distantAir(v),fog),1.);
}
)GL";
constexpr char parisFallVs[] = R"GL(#version 330 core
layout(location=0) in vec4 point;
uniform mat4 vp;
uniform vec3 eye,rightAxis,upAxis;
uniform vec2 climate,roofCenter;
uniform sampler2D roofs;
uniform float height;
out vec2 uv;
out float opacity;
void main(){
    vec3 delta=point.xyz-eye;
    vec3 v=normalize(delta);
    float range=length(delta);
    bool snow=climate.y>0.;
    uv=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    float spread=1.-smoothstep(10.,15.97,range);
    opacity=spread*smoothstep(.32,1.3,range)*(.55+.45*point.w);
    vec2 sampleAt=(point.xz-roofCenter)/vec2(80.,-80.)+.5;
    float roof=512.-textureLod(roofs,sampleAt,0.).x*544.;
    opacity*=smoothstep(0.,.21,point.y-roof);
    vec3 p=point.xyz;
    float pixel=range/height;
    if(snow){
        float radius=max(.009+.021*point.w,1.47*pixel);
        p+=radius*(uv.x*rightAxis+uv.y*upAxis);
        opacity*=climate.y*.94;
    }else{
        vec3 drop=vec3(.15,-1.,.04);
        vec3 width=cross(v,drop);
        p+=uv.y*(.077+.116*point.w)*drop;
        p+=uv.x*max(.0032,1.14*pixel)*width/max(.001,length(width));
        opacity*=climate.x*.42;
    }
    gl_Position=vp*vec4(p,1.);
}
)GL";
constexpr char parisFallFs[] = R"GL(#version 330 core
in vec2 uv;
in float opacity;
uniform vec2 climate;
uniform float day;
out vec4 color;
void main(){
    float a=1.-smoothstep(.085,1.,dot(uv,uv));
    color=vec4(mix(vec3(.63,.77,.89),vec3(1.05,1.1,1.2),float(climate.y>0.))*day,a*opacity);
}
)GL";
// A snapped overhead height map excludes rain beneath bridges, galleries,
// and roofs. It uses the geometry that is already on the GPU.
struct ParisShelter {
    F2 anchor{1e6f};
    GLuint fbo = 0, depth = 0;
    void update(PerthRenderer &city, F eye) {
        F2 xz(eye.x, eye.z);
        if (glm::length(xz - anchor) < 18.f)
            return;
        anchor = glm::floor(xz * .25f) * 4.f;
        if (!depth) {
            glGenFramebuffers(1, &fbo);
            glGenTextures(1, &depth);
            bindTexture(depth);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 512, 512, 0, GL_DEPTH_COMPONENT,
                         GL_UNSIGNED_INT, nullptr);
            sampling();
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER, fbo);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
            glDrawBuffer(GL_NONE);
            glReadBuffer(GL_NONE);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Paris • carte des abris indisponible");
        }
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, 512, 512);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDisable(GL_CULL_FACE);
        glClear(GL_DEPTH_BUFFER_BIT);
        F at(anchor.x, 0, anchor.y);
        M vp = glm::ortho(-40.f, 40.f, -40.f, 40.f, 0.f, 544.f) * glm::lookAt(at + 512.f * U, at, -Z);
        city.drawLocalDepth(vp);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
};
struct ParisAnimation {
    std::unique_ptr<ParisWorker> worker;
    Shader actor, fall;
    ParisShelter shelter;
    std::array<Buffer, ParisActivity::fixtures * 2> models;
    Buffer people, murals;
    GLuint instances = 0, fallVAO = 0, fallVBO = 0;
    ParisMoment frame{};
    void init() {
        worker = std::make_unique<ParisWorker>();
        actor.make(parisActorVs, std::string(riverLight) + parisActorFs);
        fall.make(parisFallVs, parisFallFs);
        glGenBuffers(1, &instances);
        for (int i = 0; i < int(models.size()); ++i) {
            auto &buffer = models[i];
            buffer.init(ParisActivity::model(i));
            glBindBuffer(GL_ARRAY_BUFFER, instances);
            for (unsigned k = 0; k < 2; k++) {
                glEnableVertexAttribArray(4 + k);
                glVertexAttribPointer(4 + k, 4, GL_FLOAT, GL_FALSE, sizeof(ParisActivity::Actor),
                                      reinterpret_cast<const void *>(k * sizeof(glm::vec4)));
                glVertexAttribDivisor(4 + k, 1);
            }
        }
        glGenVertexArrays(1, &fallVAO);
        glGenBuffers(1, &fallVBO);
        glBindVertexArray(fallVAO);
        glBindBuffer(GL_ARRAY_BUFFER, fallVBO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(glm::vec4), nullptr);
        glVertexAttribDivisor(0, 1);
    }
    void begin(ParisMoment now) {
        if (!worker)
            init();
        frame = now;
        if (frame.paris && !murals.vao) {
            Mesh all;
            quais_tuileries::Gallery{}.pack(all);
            murals.init(all);
        }
        // The renderer only needs the original records for Seine cruises.
        static const std::vector<Car> noCars;
        worker->submit(frame, frame.paris ? perthMap(true).metro.cars : noCars);
    }
    void prepare(PerthRenderer &city) {
        if (frame.sky.x + frame.sky.y > 0)
            shelter.update(city, frame.eye);
        worker->wait();
        auto &m = worker->result.people;
        if (!m.idx.empty()) {
            if (!people.vao)
                people.init(m);
            else {
                glBindVertexArray(people.vao);
                glBindBuffer(GL_ARRAY_BUFFER, people.vbo);
                glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(Vertex), m.v.data(), GL_STREAM_DRAW);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, people.ibo);
                people.count = m.idx.size();
                glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.idx.size() * sizeof(unsigned), m.idx.data(),
                             GL_STREAM_DRAW);
            }
        } else
            people.count = 0;
    }
    void river(Shader &program) const {
        auto &a = worker->result;
        program.set("wakeCount", a.wakeCount);
        if (a.wakeCount)
            glUniform4fv(program.loc("boats[0]"), a.wakeCount, glm::value_ptr(a.wakes[0]));
    }
    int draw(PerthRenderer &city, M vp, F eye, F sun, int light, bool mirror) {
        actor.use();
        actor.set("vp", vp);
        actor.set("eye", eye);
        actor.set("solar", sun);
        actor.set("lighting", light);
        actor.set("climate", frame.sky);
        actor.set("clouds", 11);
        actor.set("shade", 10);
        actor.set("lightVP", city.lightVP);
        actor.set("shaded", int(frame.quality == 2));
        actor.set("crowds", 0);
        if (mirror)
            glEnable(GL_CLIP_DISTANCE0);
        int submitted = 0;
        auto &data = worker->result;
        for (unsigned i = 0; i < models.size(); ++i) {
            const auto &list = data.groups[i];
            if (list.empty())
                continue;
            glBindVertexArray(models[i].vao);
            glBindBuffer(GL_ARRAY_BUFFER, instances);
            glBufferData(GL_ARRAY_BUFFER, list.size() * sizeof(ParisActivity::Actor), list.data(),
                         GL_STREAM_DRAW);
            glDrawElementsInstanced(GL_TRIANGLES, models[i].count, GL_UNSIGNED_INT, nullptr, list.size());
            submitted += models[i].count * list.size();
        }
        if (frame.paris && murals.count && quais_tuileries::Gallery::visible(frame.eye)) {
            actor.set("crowds", 1);
            murals.draw();
            submitted += murals.count;
        }
        if (people.count) {
            actor.set("crowds", 1);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            people.draw();
            glDisable(GL_BLEND);
            submitted += people.count;
        }
        if (mirror)
            glDisable(GL_CLIP_DISTANCE0);
        return submitted / 3;
    }
    void precipitate(const Camera &cam, int height, int light) {
        const auto &drops = worker->result.drops;
        if (drops.empty())
            return;
        fall.use();
        fall.set("vp", cam.vp);
        fall.set("eye", cam.eye);
        fall.set("rightAxis", glm::normalize(glm::cross(cam.dir, cam.vertical)));
        fall.set("upAxis", cam.vertical);
        fall.set("height", float(height));
        fall.set("climate", frame.sky);
        fall.set("day", light == 2 ? .68f : 1.f);
        bindTexture(shelter.depth);
        fall.set("roofs", 0);
        fall.set("roofCenter", shelter.anchor);
        glBindVertexArray(fallVAO);
        glBindBuffer(GL_ARRAY_BUFFER, fallVBO);
        glBufferData(GL_ARRAY_BUFFER, drops.size() * sizeof(glm::vec4), drops.data(), GL_STREAM_DRAW);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, drops.size());
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};
} // namespace ik
