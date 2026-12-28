#pragma once
#include "impact.hpp"
#include "mesh.hpp"

namespace ik {
// Seule la caméra bouge. L'heure du cliché reste indépendante de celle du vol.
struct Photo {
    float angle = -.23f, elevation = .117f, distance = .78f;
    float instant = 0;
    int light = 0, composition = 0;
    bool guide = true, shallow = false;
    void orbit(float dx, float dy, float zoom = 0) {
        angle = std::remainder(angle + dx, 2.f * float(pi));
        elevation = clamp(elevation + dy, -1.23f, 1.49f);
        distance = clamp(distance * expf(-zoom), .39f, 18.f);
    }
    float hour(float actual) const {
        constexpr float times[]{0, 0, 33.f / 73.f, 1};
        return light == 0 ? actual : times[light];
    }
};

// Both renderers use the same camera placement, follow dynamics and crash
// tracking. Projection and clip-space conventions stay in each renderer.
struct CameraRig {
    Photo photo;
    F eye, dir, vertical = U;
    float fov = 63;
    bool fpv = false, menu = false;
    M model;
    F damped{};
    float last = -10;

    // At a steady GPS speed the craft leans into the horizontal drag. Use
    // that bank and pitch as the gimbal's neutral pose. This is a geometric
    // correction, so pausing, seeking a replay or changing FPS cannot add lag.
    static glm::mat3 gpsMount(const Pose &a, const Params &c, glm::mat3 body, float sport) {
        if (sport >= 1.f || body[1].y <= .5f)
            return body;
        const V front = Flight::flatForward(a.q), side = glm::cross(front, up);
        const V local{glm::dot(a.v, side), 0., -glm::dot(a.v, front)};
        const V drag = acro_air::baseline(local, c.drag);
        const double weight = c.totalMass() * gravity;
        const double pitch = asin(clamp(-double(body[2].y), -1., 1.));
        const double bank = atan2(double(body[0].y), double(body[1].y));

        // A smooth five-degree travel limit keeps real braking and large
        // banks visible. No hard threshold, heading or head-input lag.
        const double strength = (1. - sport) * sm(.5, .8, body[1].y);
        const auto correct = [&](double delta) {
            constexpr double travel = 5. * pi / 180.;
            return float(strength * delta / sqrt(1. + sq(delta / travel)));
        };
        const float dp = correct(-atan2(drag.z, weight) - pitch);
        const float dr = correct(atan2(drag.x, weight) - bank);
        return body * turn(-float(bank), Z) * turn(dp, X) * turn(float(bank) + dr, Z);
    }

    void place(const Pose &a, float t, float aspect, bool title, int cam, F2 look, WaterView wet, bool city,
               Mode mode, bool paris, ImpactView hit, const AcroProfile &acro, const Params *gps = nullptr) {
        fpv = cam == 1 && !title;
        menu = title;
        F p(a.p), forward(a.q * ahead), flat(Flight::flatForward(a.q));
        // After a ricochet the airframe may enter the water facing backwards.
        // Keep the original tracking shot as the water takes over the physics.
        const bool trackImpact =
            hit || (wet && hit.event && hit.event->valid() && &hit.event->water == wet.event);
        // Blend back to the GPS camera as speed drops. Use only recorded
        // quantities so the same transition is visible in Blackbox replays.
        double speed = horiz(a.v);
        float sport = wet && !trackImpact ? 0.f
                      : mode == SPORT     ? 1.f
                      : mode == GPS       ? float(sm(12., 19., speed))
                                          : 0.f;
        float rush = sport * float(sm(2., 22., speed));
        if (trackImpact) {
            const auto &contact = hit.event->poses.front();
            flat = F(Flight::flatForward(contact.q));
            float fade = 1.f - float(sm(0., .24, hit.time));
            rush = sport * fade * float(sm(2., 22., horiz(contact.v)));
            sport *= fade;
        }
        vertical = U;
        model = glm::translate(M(1), p) * glm::mat4_cast(glm::quat(a.q));
        if (wet && !fpv) {
            const auto &contact = wet.event->poses.front();
            if (!trackImpact)
                flat = F(Flight::flatForward(contact.q));
            p = F(contact.p);
            float follow = float(sm(.0, .32, wet.time));
            auto anchor = wet.event->at(min(.18, wet.time)).p;
            p = glm::mix(p, F(anchor.x, .017, anchor.z), follow);
        }
        if (menu) {
            eye = {3 * sinf(t * .08f), 39 + 2 * sinf(t * .15f), -44 - 11 * sinf(t * .05f)};
            dir = glm::normalize(F(.015 + .05 * sin(.046 * t), .073, -1));
            fov = 51;
            if (city) {
                eye = F(52.f + 25.f * sinf(.062f * t), 11.f + 3.f * cosf(.09f * t), 30);
                dir = glm::normalize(F(97, 50, -283) - eye);
                fov = 56;
            }
            if (paris) {
                eye = F(-80.f + 37.f * sinf(.081f * t), 86.f + 8.f * cosf(.09f * t), -526.f);
                dir = glm::normalize(F(374, 112, -164) - eye);
                fov = 52;
            }
            F side = glm::normalize(glm::cross(dir, U));
            F pos = eye + dir * .54f + side * (.118f * aspect) + U * (-.021f + .008f * sinf(t * .97f));
            model = glm::translate(M(1), pos) * glm::rotate(M(1), float(pi - .92 + .14 * sin(t * .23)), U) *
                    glm::rotate(M(1), -.37f + .037f * cosf(.73f * t), X) *
                    glm::rotate(M(1), .093f + .05f * sinf(t * .46f), Z);
        } else if (cam == 3) {
            F lateral = glm::cross(flat, U);
            F back = -flat * cosf(photo.angle) + lateral * sinf(photo.angle);
            eye = p + (back * cosf(photo.elevation) + U * sinf(photo.elevation)) * photo.distance;
            eye.y = max(eye.y, max(0.f, (city ? 0.f : float(height(eye.x, eye.z)))) + .13f);
            if (!city && photo.composition == 0)
                for (auto site : {start, finish})
                    if (horiz(V(eye) - site) < pad + .10 && eye.y > site.y - 1)
                        eye.y = max(eye.y, float(site.y) + .11f);
            dir = glm::normalize(p - eye);
            fov = 49;
        } else if (city && cam == 4 && (!wet || trackImpact)) {
            eye = p + U * 1.72f;
            dir = -U;
            vertical = flat;
            fov = 59;
        } else if (fpv) {
            eye = p + forward * .101f + F(a.q * up) * .012f;
            if (trackImpact) {
                // Keep the lens on the near side of a wall or the ground.
                F normal(hit.event->normal);
                eye += normal * max(0.f, .052f - glm::dot(eye - F(hit.event->origin), normal)) *
                       float(1. - sm(.0, .35, hit.time));
                if (city && perthMap(paris).intersects(V(p), V(eye), V(.044)))
                    eye = p;
                if (!city)
                    eye.y = max(eye.y, .049f + max(0.f, float(height(eye.x, eye.z))));
            }
            // Le fragment émergé vient de la dernière vue à la surface.
            if (wet)
                eye.y = max(.012f, eye.y);
            // Partially compensate the steep Sport pitch, keeping roll and head input.
            float pitch = -.72f * sport * asinf(clamp(forward.y, -1.f, 1.f));
            float mount = mode == ACRO ? acro.angle() : .113f;
            auto body = glm::mat3_cast(glm::quat(a.q));
            if (gps && mode == GPS && !wet && !trackImpact)
                body = gpsMount(a, *gps, body, sport);
            auto r = body * turn(look.x) * turn(mount + pitch + look.y, X);
            if (trackImpact) {
                float age = hit.time, kick = float(hit.event->intensity) * expf(-13.f * age);
                r = r * turn(.138f * kick * sinf(62.f * age), X) * turn(.092f * kick * sinf(91.f * age), Z);
            }
            dir = r * (-Z);
            vertical = r * U;
            fov = mode == ACRO ? float(acro.fov) : 79 + 10 * rush;
        } else if (trackImpact) {
            // Keep the camera upright as the body rolls. Hold the original
            // heading, then slide to one side to reveal the rebound.
            float age = hit.time, strength = hit.event->intensity;
            float pull = float(sm(.02, .92, age));
            F normal(hit.event->normal), side = glm::cross(flat, U);
            float sign = glm::dot(side, normal) < 0.f ? -1.f : 1.f;
            F offset = -flat * (1.24f + .35f * rush) + U * (.46f + .10f * rush) + side * .035f;
            if (cam == 2) {
                offset = radial(.29f * t) * 3.1f + U * (1.08f + .29f * sinf(.42f * t));
                offset *= 1.f - .46f * float(sm(0., .57, age));
            }
            offset += side * (sign * .69f * pull) + U * (.33f * pull);
            offset *= 1.f - .39f * float(sm(.03, .44, age));
            offset += U * (.066f * strength * sinf(51.f * age) * expf(-10.f * age));
            float gap = glm::dot(offset, normal);
            if (gap < .24f && abs(normal.y) < .85f) {
                offset += normal * (.24f - gap) + side * (.7f * sign);
            }
            if (wet) {
                float retreat = float(sm(.0, 1.32, wet.time));
                offset *= 1.f + .94f * retreat;
                offset += U * (.36f * retreat + float(.045 * wet.event->intensity * sin(57. * wet.time) *
                                                      exp(-9. * wet.time)));
            }
            eye = p + offset;
            eye.y = max(eye.y, (city ? 0.f : float(height(eye.x, eye.z))) + .22f);
            F target = glm::normalize(p - eye);
            if (cam != 2) {
                double descent = hit.event->poses.front().v.y;
                F initial = glm::normalize(flat + U * float(-.125 + clamp(.03 * descent, -.24, .25)));
                if (glm::dot(initial, target) > .35f)
                    target = glm::normalize(glm::mix(initial, target, float(sm(0., .19, age))));
            }
            dir = target;
            fov = cam == 2 ? 45.f : 65.f + 10.f * rush - 16.f * pull;
        } else if (cam == 2) {
            F target = p + radial(.29f * t) * 3.1f + U * (1.08f + .29f * sinf(.42f * t));
            if (t < last || t - last > .3 || glm::length(target - damped) > 6.f)
                damped = target;
            else
                damped = glm::mix(damped, target, 1.f - expf(-5.4f * (t - last)));
            // At high speed a world-space spring can lag by more than the
            // orbital radius, flying through the drone as it turns.
            F lag = damped - target;
            float lagDistance = glm::length(lag);
            if (lagDistance > 1.45f)
                damped = target + lag * (1.45f / lagDistance);
            eye = damped;
            eye.y = max(eye.y, (city ? 0.f : float(height(eye.x, eye.z))) + .22f);
            last = t;
            fov = 45;
        } else {
            F side = glm::cross(flat, U);
            eye = p - flat * (1.24f + .35f * rush) + U * (.46f + .10f * rush) + side * .035f;
            eye.y = max(eye.y, (city ? 0.f : float(height(eye.x, eye.z))) + .22f);
            double descent = wet ? wet.event->poses.front().v.y : a.v.y;
            dir = glm::normalize(flat + U * float(-.125 + clamp(.03 * descent, -.24, .25)));
            fov = 65 + 10 * rush;
            if (wet) {
                float frame = float(sm(.0, .35, wet.time)), pull = float(sm(.0, 1.43, wet.time));
                float force = wet.event->intensity;
                eye += U * (pull * .54f + frame * .12f) + side * pull * .29f -
                       flat * (.15f + .56f * force) * pull;
                eye += U * float(.045 * force * sin(57. * wet.time) * exp(-9. * wet.time));
                dir =
                    glm::normalize(glm::mix(dir, glm::normalize(p + U * (.05f + .21f * force) - eye), frame));
            }
        }
        if (!menu && !fpv && (!wet || trackImpact) && (city || cam == 0 || cam == 2)) {
            // The camera probe is larger than the skids' ground clearance.
            F pivot = p + .04f * U;
            F delta = eye - pivot;
            float len = glm::length(delta);
            if (city && len > .2f && perthMap(paris).intersects(V(pivot), V(eye), V(.09))) {
                float a = 0.f, b = 1;
                for (int i = 0; i < 7; ++i) {
                    float m = (a + b) * .5f;
                    if (perthMap(paris).intersects(V(pivot), V(pivot + delta * m), V(.09)))
                        b = m;
                    else
                        a = m;
                }
                eye = pivot + delta * a;
            } else if (!city && len > .2f) {
                // Stop at the near side of a chalet or ridge even if the
                // desired position is in free space on the other side.
                const int steps = int(ceilf(len / .10f));
                for (int i = 1; i <= steps; ++i) {
                    F sample = pivot + delta * (float(i) / steps);
                    if (cabinContact(V(sample)) || sample.y < height(sample.x, sample.z) + .08) {
                        eye = pivot + delta * (float(max(0, i - 2)) / steps);
                        break;
                    }
                }
            }
        }
        if (!menu && cam == 2 && !trackImpact) {
            // Frame after obstacle avoidance. Limit the look-ahead to keep
            // the drone inside the shot while passing close to a wall.
            F aim = p - eye;
            F lead = F(a.v) * (wet ? float(.045 * (1. - sm(.0, .18, wet.time))) : .045f);
            float scale = min(1.f, .16f * glm::length(aim) / max(.001f, glm::length(lead)));
            F to = aim + scale * lead;
            dir = glm::length(glm::cross(to, U)) > .01f ? glm::normalize(to) : flat;
        }
    }
};
} // namespace ik
