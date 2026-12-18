#pragma once
#include "immersion.hpp"
#include "mesh.hpp"
namespace ik {
// Nappe d'eau et gouttes en coordonnées monde. La vitesse horizontale
// décale le centre de la gerbe dans la direction du vol.
struct Plume {
    struct Vertex {
        F p;
        F2 uv;
        F detail;
    };
    GLuint vao = 0, vbo = 0;
    std::vector<Vertex> vertices;
    void init() {
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        for (unsigned i = 0; i < 3; i++) {
            int offset[] = {0, 3, 5};
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, i == 1 ? 2 : 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                  reinterpret_cast<void *>(sizeof(float) * offset[i]));
        }
        vertices.reserve(20000);
    }
    void quad(Vertex a, Vertex b, Vertex c, Vertex d) { vertices.insert(vertices.end(), {a, b, c, a, c, d}); }
    void build(WaterView wet, int quality, F eye, F cameraRight) {
        vertices.clear();
        if (!wet || wet.time > 1.65)
            return;
        auto &hit = *wet.event;
        float power = hit.intensity, age = wet.front(), time = wet.time;
        F origin(hit.origin), flow = F(hit.horizontal);
        float speed = glm::length(flow);
        if (speed > 22)
            flow *= 22.f / speed;
        F drift = flow * .053f;
        // La lèvre du cratère se déchire avant que les gouttes ne retombent.
        // On réutilise le même champ de vitesses pour la nappe et ses filaments.
        auto eject = [&](float a) {
            float along = glm::dot(radial(a), flow) / max(1.f, speed);
            return .85f + .14f * sinf(9 * a) + .14f * cosf(5 * a + .5f) + .093f * sinf(17 * a) +
                   .07f * along + .044f * cosf(32 * a);
        };
        auto sheet = [&](float t, bool inward) {
            float life = inward ? .16f + .15f * power : .115f + .2f * power;
            if (t <= 0 || t > life)
                return;
            int n = quality == 0 ? 80 : 168;
            float radius = inward ? .049f : .109f;
            F centre = origin + drift * float(sm(0, .15, t + hit.entry));
            auto knot = [&](int i, int j) {
                float a = i * float(2 * pi / n);
                F ray = radial(a);
                float forward = glm::dot(ray, flow) / max(1.f, speed);
                float m = eject(a + (inward ? .95f : 0.f));
                float v = (1.03f + 1.92f * power) * m * (inward ? .81f : 1.f);
                float y = max(.0f, v * t - 4.903f * t * t);
                float u = float(j) / 4;
                float stretch = inward ? .038f : (.39f + .79f * power) * t;
                float r = radius + stretch * (.64f + .37f * u + .16f * m + .19f * forward);
                r += sinf(u * 3.14159f) * y * (inward ? .14f : -.15f);
                F pos = centre + ray * r + U * (.002f + u * y);
                float alpha = float(sm(.0, .017, t) * sm(.0, .04, y) * (1. - sm(.19, 1., t / life)));
                return Vertex{pos, F2(float(i) * 26 / n, u), F(0, alpha, .51f + .38f * ray.x + .17f * m)};
            };
            for (int i = 0; i < n; i++)
                for (int j = 0; j < 4; j++)
                    quad(knot(i, j), knot(i + 1, j), knot(i + 1, j + 1), knot(i, j + 1));
        };
        sheet(age, false);
        sheet(age - .104f - .048f * power, true);
        int count = int((quality == 0 ? 182 : quality == 1 ? 343 : 565) * (1.f + power));
        int filaments = quality == 0 ? 15 : quality == 1 ? 28 : 40;
        int per = int(9 + 16 * power);
        for (int i = 0; i < count + filaments * per; i++) {
            auto random = [&](unsigned j) { return float(unit(397u * i + 18371u * j + 37)); };
            bool jet = i >= count, leg = !jet && i % 6 == 0;
            bool centre = !leg && i % 5 == 1;
            float delay = random(1) * (leg ? .035f : .106f) + (centre ? .076f : 0.f);
            float theta = 6.283185f * random(2);
            float launch = (1.19f + 3.33f * power) * (.29f + .85f * random(3));
            float out = (.61f + 1.47f * power) * (.38f + 1.1f * random(4));
            float radius = (.0011f + .0053f * sq(random(5))) * (.74f + .59f * power);
            if (leg) {
                launch *= .51f;
                out *= .73f;
            }
            if (jet) {
                unsigned cluster = (i - count) / per;
                float direction = (cluster + float(unit(cluster + 741))) * 6.283185f / filaments;
                theta = direction + .17f * (random(2) - .5f);
                centre = cluster % 4 == 0;
                float u = random(11);
                launch = (1.21f + 2.55f * power) * eject(direction) * (.44f + .57f * u);
                delay = .035f * (1.f - u) + random(7) * .026f + (centre ? .101f + .047f * power : 0.f);
                out = (.44f + .82f * power) * (.63f + .54f * u + .17f * random(4));
                radius = (.0017f + .0035f * (1.f - u) + .0065f * sq(random(6))) * (.67f + .48f * power);
            }
            float t = (leg ? time : age) - delay;
            if (t <= 0)
                continue;
            F r = radial(theta);
            if (centre)
                out *= .35f;
            F source = origin;
            if (leg) {
                F offset = F(hit.poses.front().q *
                             V(i % 4 < 2 ? -hit.arm : hit.arm, -foot, (i / 6) % 4 < 2 ? -hit.arm : hit.arm));
                source = F(hit.poses.front().p) + offset;
                source.y = 0;
            } else
                source += drift * min(1.f, (age - t + .04f) * 9.f);
            F travel = r * out + flow * (leg ? .12f : jet ? .106f : .18f);
            F start = source + r * (centre ? .018f : leg ? .015f : .098f);
            float y = .007f + launch * t - 4.903f * t * t;
            if (y <= .001f) {
                // Rebond capillaire à l'endroit exact où une goutte recoupe le lac.
                if (jet || i % 4 != 0)
                    continue;
                float arrival = (launch + sqrtf(launch * launch + .137284f)) / 9.806f;
                float since = t - arrival;
                if (since < 0 || since > .29f)
                    continue;
                F p = start + travel * arrival + U * .002f;
                float span = .009f + since * (.37f + .13f * random(7));
                F x = X * span, z = Z * span;
                F info(2, float(1. - sm(.0, .29, since)) * .32f, random(9));
                quad({p - x - z, {-1, -1}, info}, {p + x - z, {1, -1}, info}, {p + x + z, {1, 1}, info},
                     {p - x + z, {-1, 1}, info});
                continue;
            }
            F v = travel + U * (launch - 9.806f * t);
            F p = start + travel * t + U * y;
            F view = eye - p;
            if (glm::dot(view, view) < .001f)
                continue;
            F cross = glm::cross(v, view);
            F side = glm::length(cross) > .0005f ? glm::normalize(cross) : cameraRight;
            F axis = glm::cross(view, side);
            if (glm::length(axis) < 1.e-6f)
                continue;
            float streak = jet ? .0058f : .00186f;
            F x = side * radius, z = glm::normalize(axis) * (radius + streak * glm::length(v));
            F detail(1, .48f + .46f * random(6), random(8));
            // Les jets compacts s'atomisent au sommet de leur trajectoire.
            if (jet) {
                float blend = float(sm(.0, .125, t)) * (1.f - float(sm(.18 * launch, .28 * launch, t)));
                F info(3, .19f * blend, random(8));
                F spread = x * 6.2f, length = z * 2.7f;
                quad({p - spread - length, {-1, -1}, info}, {p + spread - length, {1, -1}, info},
                     {p + spread + length, {1, 1}, info}, {p - spread + length, {-1, 1}, info});
            }
            quad({p - x - z, {-1, -1}, detail}, {p + x - z, {1, -1}, detail}, {p + x + z, {1, 1}, detail},
                 {p - x + z, {-1, 1}, detail});
        }
    }
    void draw() {
        if (vertices.empty())
            return;
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(vertices.size() * sizeof(Vertex)), vertices.data(),
                     GL_STREAM_DRAW);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(vertices.size()));
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};
constexpr char sprayVs[] = R"GL(#version 330 core
layout(location=0)in vec3 pos;
layout(location=1)in vec2 tc;
layout(location=2)in vec3 spec;
out vec3 detail;
out vec2 uv;
out vec3 world;
uniform mat4 vp;
void main(){
 world=pos;detail=spec;uv=tc;
 gl_Position=vp*vec4(pos,1.);
}
)GL";
constexpr char sprayFs[] = R"GL(#version 330 core
in vec3 detail,world;in vec2 uv;
out vec4 color;
uniform sampler2D grain;
uniform float time;
void main(){
 if(detail.x>.5){
   float r=length(uv);
   if(r>1.) discard;
   if(detail.x>2.5){
     color=vec4(.74,.906,.94,detail.y*(1.-smoothstep(.0,.97,r)));
   }else if(detail.x>1.5){
     float crest=smoothstep(.57,.84,r)*(1.-smoothstep(.84,1.,r));
     float hollow=smoothstep(.42,.64,r)*(1.-smoothstep(.64,.81,r));
     color=vec4(mix(vec3(.03,.16,.19),vec3(.76,.94,.98),crest),detail.y*(.72*crest+.56*hollow));
   }else{
     float highlight=exp(-6.*length(uv-vec2(-.28,.4)));
     vec3 tint=mix(vec3(.27,.554,.651),vec3(1.,.945,.794),detail.z);
     tint*=.79+.18*uv.y+.23*smoothstep(.39,.69,r);
     color=vec4(tint+highlight*.75,detail.y*(1.-smoothstep(.47,1.,r)));
   }
 }else{
   float n=texture(grain,(uv*vec2(4.,8.)+vec2(time*.67,time*5.))/256.).r;
   float fleck=texture(grain,(world.xz*113.+world.y*31.)/256.).r;
   float crest=smoothstep(.15,.83,uv.y+.35*n);
   float thread=smoothstep(.28,.65,.55*n+.45*fleck);
   float shade=clamp(.27+.5*detail.z+thread*.25,0.,1.);
   vec3 tint=mix(vec3(.044,.27,.374),vec3(.39,.704,.789),shade);
   tint=mix(tint,vec3(.92,.983,.98),.47*crest+.25*thread);
   float edge=1.-smoothstep(.38,1.,uv.y+.45*(.5-thread));
   float alpha=detail.y*(.13+.61*thread)*edge;
   color=vec4(tint,alpha);
 }
}
)GL";
// La ligne d'eau traverse l'optique avant la perte de la liaison.
// Après immersion, la direction des rayons est reconstruite par pixel.
constexpr char lensFs[] = R"GL(#version 330 core
in vec2 uv;out vec4 color;
uniform sampler2D image,grain;
uniform vec3 forward,vertical,lateral,solar;
uniform float time,age,aspect,power,depth;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float n(vec2 p){return texture(grain,p/256.).r;}
float bubbles(vec2 p,float layer){
 vec2 cell=floor(p);
 vec2 center=vec2(hash(cell),hash(cell+42.))*.61+.2;
 vec2 radial=fract(p)-center;
 float size=.035+.17*pow(hash(cell+17.),4.);
 float r=length(radial*vec2(1.,1.16))/size;
 float edge=smoothstep(.51,.89,r)*(1.-smoothstep(.83,1.15,r));
 float light=1.-smoothstep(.0,.33,length(radial/size-vec2(-.27,.52)));
 return (.27*edge+.71*light)*smoothstep(.36,.88,hash(cell+layer*11.));
}
void main(){
 vec2 screen=(uv-.5)*vec2(aspect,1.);
 float jitter=hash(floor(gl_FragCoord.xy)+floor(age*60.));
 float turb=n(screen*3.1+age*vec2(1.7,-2.3))-.5;
 float rough=n(screen*vec2(22.,37.)+age*8.)-.5;
 float level=-depth*4.1+(age*.34)+.088*turb+.019*rough;
 float tilt=dot(screen,vec2(lateral.y,vertical.y));
 float surface=mix(tilt,screen.y,smoothstep(.03,.13,age));
 float inside=1.-smoothstep(level-.061,level+.054,surface);
 vec2 distortion=vec2(turb,.48*turb+rough)*.044;
 vec3 dry=texture(image,clamp(uv+distortion*(1.+power),.0,1.)).rgb;
 vec3 dir=normalize(forward+1.65*(screen.x*lateral+screen.y*vertical)+vec3(rough,turb,.0)*.071);
 float sun=max(0.,dot(normalize(solar+vec3(.0,.71,.0)),dir));
 float radiance=smoothstep(-.4,.74,dir.y+.21*turb+.102*rough);
 float shaft=n(vec2((screen.x+.11)/(1.31-screen.y)*26.+time*1.4,1.64))*.75;
 vec3 sea=mix(vec3(.006,.069,.096),vec3(.094,.503,.567),radiance);
 sea+=vec3(.029,.156,.186)*shaft+vec3(.65,.801,.664)*pow(sun,9.)*(.82+.37*turb);
 vec2 p=screen+distortion*.56-vertical.xy*.013;
 float foam=bubbles(p*vec2(8.,7.)-vec2(age*.89,age*4.1),1.);
 foam+=.67*bubbles(p*17.-vec2(-age*1.37,age*6.6),2.);
 foam+=.52*bubbles(p*35.-vec2(age*3.,age*11.),3.);
 sea+=vec3(.671,.889,.91)*foam*(.46+.64*power);
 float rim=exp(-abs(surface-level)*72.);
 vec3 c=mix(dry,sea,inside)+rim*vec3(.32,.43,.42)*(.91+turb*.58+rough*.76);
 c*=.98-.45*dot(screen,screen);
 float loss=smoothstep(.29,.98,age+rough*.034);
 float line=hash(vec2(floor(gl_FragCoord.y*.35),floor(age*30.)));
 float noise=(jitter-.44)*(.035+.43*loss)*(line+.31);
 c=mix(c+noise,vec3(.006,.029,.041)+.027*jitter,loss);
 color=vec4(c,smoothstep(.0,.025,time)*smoothstep(-.09,-.011,age));
}
)GL";
} // namespace ik
