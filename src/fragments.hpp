#pragma once
#include "mesh.hpp"
#include "impact.hpp"

// Included after the renderer's Shader helper.
namespace ik {
struct Fragments {
    struct Vertex {
        F p, uvKind;
        glm::vec4 tint;
    };
    Shader shader;
    GLuint vao = 0, vbo = 0;
    std::vector<Vertex> vertices;

    void init() {
        shader.make(R"GL(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 uvKind;
layout(location=2) in vec4 tint;
uniform mat4 vp;
uniform vec3 normal;
out vec3 detail;
out vec4 colour;
out float height;
void main(){
    detail=uvKind;
    colour=tint;
    height=dot(normal,position);
    gl_Position=vp*vec4(position,1.);
}
)GL",
                    R"GL(#version 330 core
in vec3 detail;
in vec4 colour;
in float height;
out vec4 result;
float hash(vec2 p){
    vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973));
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float noise2d(vec2 p){
    vec2 i=floor(p),f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void main(){
    if(height<0.) discard;
    float a=colour.a;
    vec2 uv=detail.xy;
    if(detail.z<.5){
        float r=dot(uv,uv);
        if(r>=1.) discard;
        float density=.7*noise2d(uv*3.1)+.3*noise2d(uv*8.6);
        a*=smoothstep(0.,.04,height)*(1.-smoothstep(.0,.98,r))*(.36+1.23*density);
    }else if(detail.z>1.5){
        // A hot core with a short, cooling trail. Add light without darkening the scene.
        float core=exp(-19.*uv.x*uv.x);
        a*=(.15*exp(-3.*uv.x*uv.x)+core)*(1.-smoothstep(.68,1.,abs(uv.y)))*(.64+.36*uv.y);
        result=vec4((colour.rgb+vec3(.15,.24,.31)*core)*a,0.);
        return;
    }
    result=vec4(colour.rgb*a,a);
}
)GL");
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        for (unsigned i = 0; i < 3; ++i) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, i == 2 ? 4 : 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                  reinterpret_cast<void *>(i * sizeof(F)));
        }
        vertices.reserve(384);
    }

    void quad(F center, F x, F y, float kind, glm::vec4 tint) {
        Vertex a{center - x - y, {-1, -1, kind}, tint}, b{center + x - y, {1, -1, kind}, tint};
        Vertex c{center + x + y, {1, 1, kind}, tint}, d{center - x + y, {-1, 1, kind}, tint};
        vertices.insert(vertices.end(), {a, b, c, a, c, d});
    }

    void draw(ImpactView hit, int quality, F eye, F cameraRight, const M &vp, float daylight) {
        if (!hit || hit.time < 0 || hit.time > 1.4)
            return;
        const auto &event = *hit.event;
        float age = float(hit.time), power = float(event.intensity);
        F normal(event.normal), incoming(event.poses.front().v);
        F lateral = glm::normalize(glm::cross(normal, abs(normal.y) < .9f ? U : X));
        F tangent = glm::cross(normal, lateral);
        float speed = -glm::dot(incoming, normal);
        F flow = incoming + normal * speed;
        flow *= min(1.f, 16.f / max(.01f, glm::length(flow)));
        // Keep the millimetre-scale geometry relative to the contact even far from the map origin.
        F origin(event.origin), camera = eye - origin;
        F light = glm::mix(F(.87f, .78f, .71f), F(1.f, .99f, .97f), clamp(daylight, 0.f, 1.f));
        float force = .23f + .77f * power;
        int dust = 4 + int((5 + 3 * quality) * power);
        int chips = 3 + int((7 + 4 * quality) * power);
        int sparks = !event.soft && speed > 4.f ? int(9 * sm(.56, .96, power)) : 0;
        vertices.clear();
        // Fixed seeds per family keep trajectories identical on replay and on quality changes.
        for (int j = 0; j < dust + chips + sparks; j++) {
            bool puff = j < dust, hot = j >= dust + chips;
            int i = puff ? j : hot ? j - dust - chips + 128 : j - dust + 64;
            auto random = [i](unsigned k) { return float(unit(i * 1817u + k * 12973u + 53u)); };
            float t = age - random(1) * (hot ? .014f : .042f);
            if (t <= 0)
                continue;
            float angle = 2.39996f * i + .71f * random(2);
            F ray = lateral * cosf(angle) + tangent * sinf(angle);
            if (puff) {
                float life = (.57f + .69f * random(3)) * (.56f + .44f * power);
                if (t >= life)
                    continue;
                float u = t / life, expansion = 1.f - expf(-4.3f * t);
                F launch = ray * (.13f + .47f * random(4)) + normal * (.07f + .21f * random(5));
                F p = normal * .018f + (launch * force + flow * .021f) * expansion + U * (.14f * t);
                float size = .05f + (.15f + .25f * random(6)) * force * sqrtf(u);
                F view = camera - p;
                float distance = glm::length(view);
                if (distance < .07f)
                    continue;
                F side = glm::cross(view / distance, cameraRight);
                if (glm::length(side) < .01f)
                    continue;
                F vertical = glm::normalize(side);
                F horizontal = glm::cross(vertical, view / distance);
                F x = cosf(angle) * horizontal + sinf(angle) * vertical;
                F y = cosf(angle) * vertical - sinf(angle) * horizontal;
                float alpha = float(sm(.07, size + .14, distance) * sm(0., .05, t) * (1. - sm(.18, 1., u)));
                F tint = event.soft ? F(.55f, .57f, .38f) : F(.79f, .74f, .66f);
                quad(p, x * size, y * size * .82f, 0,
                     {light * tint * (.82f + .25f * random(7)), alpha * force * (event.soft ? .09f : .21f)});
                continue;
            }

            float life = hot ? .066f + .11f * random(3) : .59f + .78f * random(3);
            if (t >= life)
                continue;
            float fade = float(1. - sm(.45, 1., t / life));
            float launch = (.72f + random(4) * 2.54f) * force;
            F motion = ray * ((.63f + 2.28f * random(5)) * force) + flow * (.039f + .071f * random(6));
            if (hot)
                motion *= 2.f;
            F v = motion + normal * launch;
            F g = -U * float(gravity);
            F p = v * t + g * (.5f * t * t);
            if (hot) {
                F tail = (v + g * t) * min(t, .018f);
                F side = glm::cross(tail, camera - p);
                if (glm::length(side) > .00001f)
                    quad(p - .5f * tail, glm::normalize(side) * .009f, tail * .5f, 2,
                         {1.38f, .56f, .085f, fade});
                continue;
            }
            // Reflect once at the contact plane, then let friction stop the shards.
            float spin = t;
            if (normal.y > .05f) {
                float arrival = 2.f * launch / (float(gravity) * normal.y);
                if (t > arrival) {
                    float bounce = event.soft ? .08f : .29f;
                    float dt = min(t - arrival, arrival * bounce);
                    F drift = motion + (g + normal * (float(gravity) * normal.y)) * arrival;
                    p = v * arrival + g * (.5f * arrival * arrival);
                    p += (drift * .47f + normal * (bounce * launch)) * dt + g * (.5f * dt * dt);
                    spin = arrival + dt * .42f;
                }
            }
            float size = (.009f + .021f * random(7)) * (.7f + .3f * power);
            p += normal * (.41f * size);
            auto rotation = turn(angle + spin * (13.f + 36.f * random(8)), glm::normalize(ray + normal));
            F x = rotation * lateral * size, y = rotation * tangent * size * (event.soft ? .48f : .66f);
            F tint = event.soft ? glm::mix(F(.14f, .24f, .07f), F(.51f, .59f, .18f), random(9))
                                : glm::mix(F(.10f, .13f, .16f), F(.83f, .79f, .69f), random(9));
            // Two facets catch different amounts of skylight as the chip tumbles.
            F fold = rotation * normal * (size * (event.soft ? .13f : .32f));
            F a = p + x, b = p - x - y * (event.soft ? .03f : .47f);
            auto facet = [&](F c) {
                F n = glm::normalize(glm::cross(b - a, c - a));
                glm::vec4 colour(light * tint * (.62f + .5f * abs(n.y)), fade);
                F kind(0, 0, 1);
                vertices.insert(vertices.end(), {{a, kind, colour}, {b, kind, colour}, {c, kind, colour}});
            };
            facet(p - .38f * x + y + fold);
            facet(p + .17f * x - y + fold);
        }
        if (vertices.empty())
            return;
        shader.use();
        shader.set("vp", glm::translate(vp, origin));
        shader.set("normal", normal);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(vertices.size() * sizeof(Vertex)), vertices.data(),
                     GL_STREAM_DRAW);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(vertices.size()));
        glDepthMask(GL_TRUE);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_BLEND);
    }
};
} // namespace ik
