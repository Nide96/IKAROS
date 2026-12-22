#pragma once
#include "pedestrian.hpp"

namespace ik {
// Half-open interval in the original route or rider table. Keep the global
// indices when partitioning so animation seeds and draw order never change.
struct ActorRange {
    unsigned first = 0, end = ~0u;
};
} // namespace ik

// CPU poses shared by rendering and fixed-step contacts. Queries are local
// to the camera or the aircraft. Animation time and identity are independent
// of the search radius and of the graphics quality.
namespace ik::paris_walk {
// Each route has a straight section in both directions with half-circle
// returns. These metre coordinates are local to the same chart as paris.hpp.
// Sampled offline against the Paris collision meshes every 12 cm, with the
// street raster as an additional kerb exclusion. The Rivoli gallery was
// probed from below its ceiling. No terrain queries or streaming in flight.
struct Course {
    F2 start, axis;
    float length, radius;
    int people, first, count;
    // Inward clearance in metres. Uneven paving limits the safe envelope.
    float room = .80f, clearance = 5.f;
};
struct Knot {
    // Centimetres along the axis and heights at -radius and +radius.
    int16_t station, inner, outer;
};
// clang-format off
inline constexpr Course courses[]{
    {{2779.5814302f, -916.7919777f}, {0.8940009f, 0.4480652f}, 123, 0.61f, 12, 0, 28}, // Arcades
    {{2772.2784097f, -893.2933758f}, {0.8940009f, 0.4480652f}, 73, 1, 12, 28, 39, .10f, 3.f}, // Rivoli
    {{2748.2577691f, -887.7708017f}, {0.8940009f, 0.4480652f}, 122, 1.6f, 16, 67, 29, .34f}, // Tuileries
    {{3319.4268179f, -490.2518052f}, {0.9366731f, 0.350205f}, 42, 1.45f, 8, 96, 4}, // Cour Napoleon
    {{3329.9748635f, -475.6319989f}, {-0.350205f, 0.9366731f}, 48, 1.65f, 9, 100, 8}, // Cour Napoleon
    {{3343.4468702f, -463.1218017f}, {-0.350205f, 0.9366731f}, 37, 1.25f, 7, 108, 2}, // Cour Napoleon
    {{3291.7438619f, -433.3426324f}, {0.9366731f, 0.350205f}, 55, 1.4f, 8, 110, 4}, // Cour Napoleon
    {{4261.8876906f, 393.5481936f}, {0.8933727f, 0.4493164f}, 56, 1.6f, 10, 114, 12, .34f}, // Notre Dame
    {{4253.8105157f, 405.1567785f}, {0.8933727f, 0.4493164f}, 57, 1.25f, 10, 126, 16, .30f}, // Notre Dame
    {{4049.2170831f, 1170.0357013f}, {-0.3202563f, 0.9473309f}, 52, 1.6f, 10, 142, 9}, // Pantheon
    {{4009.0014241f, 1182.8302615f}, {0.9473309f, 0.3202563f}, 25, 1.4f, 5, 151, 3}, // Pantheon
    {{4057.1428627f, 1165.3259224f}, {-0.3202563f, 0.9473309f}, 68, 1.2f, 7, 154, 11}, // Pantheon
    {{-122.0416093f, -584.6039206f}, {0.7059732f, -0.7082385f}, 36, 1.65f, 10, 165, 2}, // Trocadero
    {{-145.424808f, -614.9720951f}, {0.7059732f, -0.7082385f}, 26, 1.35f, 6, 167, 4}, // Trocadero
    {{319.3119147f, -129.8440898f}, {0.7073883f, -0.7068252f}, 62, 1.65f, 12, 171, 2}, // Eiffel
    {{298.1088486f, -155.3083782f}, {0.7073883f, -0.7068252f}, 56, 1.25f, 8, 173, 2}, // Eiffel
    {{339.8143497f, -120.6435376f}, {0.7073883f, -0.7068252f}, 46, 1.25f, 8, 175, 2}, // Eiffel
    {{3909.5363770f, -3238.1408691f}, {0.9976204f, 0.0689453f}, 25, 1.15f, 6, 177, 10, .35f}, // Sacre
    {{1644.2025898f, 69.6903214f}, {0.9963897f, 0.0848977f}, 34, 1.25f, 6, 187, 4}, // Invalides
    {{1645.5833352f, 41.7065129f}, {0.9963897f, 0.0848977f}, 36, 1.25f, 7, 191, 4}, // Invalides
    {{3076.5656765f, -1580.3116576f}, {0.9925812f, -0.1215833f}, 16.7630546f, 0.87f, 4, 195, 4}, // Garnier
};
inline constexpr Knot ground[]{
    // Arcades 1
    {-61, 624, 624}, {455, 619, 619}, {671, 620, 619}, {1187, 624, 625}, {2159, 639, 640},
    {2603, 635, 638}, {2771, 636, 636}, {3648, 642, 641}, {3828, 638, 636}, {3984, 645, 642},
    {4212, 649, 644}, {4536, 649, 650}, {4752, 650, 647}, {4848, 649, 651}, {5340, 656, 656},
    {5580, 655, 655}, {6144, 656, 657}, {7392, 633, 634}, {7524, 632, 631}, {7620, 633, 630},
    {7704, 636, 631}, {7764, 634, 631}, {8088, 638, 634}, {8340, 640, 634}, {9673, 638, 633},
    {11341, 648, 643}, {11905, 647, 644}, {12361, 649, 647},
    // Rivoli 2
    {-100, 667, 679}, {212, 664, 675}, {368, 668, 679}, {464, 669, 682}, {728, 670, 683},
    {872, 670, 691}, {980, 676, 697}, {1304, 692, 698}, {1748, 687, 706}, {1904, 685, 702},
    {2156, 674, 691}, {2264, 674, 687}, {2516, 676, 688}, {2660, 676, 696}, {2768, 682, 702},
    {3092, 699, 702}, {3152, 698, 702}, {3404, 685, 690}, {3560, 678, 686}, {3788, 673, 681},
    {3944, 677, 685}, {4040, 678, 688}, {4304, 679, 690}, {4448, 680, 697}, {4556, 685, 702},
    {4880, 700, 702}, {4940, 699, 702}, {5192, 686, 689}, {5348, 678, 686}, {5576, 674, 682},
    {5744, 679, 687}, {5840, 679, 690}, {6092, 677, 689}, {6236, 677, 696}, {6344, 682, 701},
    {6668, 697, 701}, {7124, 688, 706}, {7268, 685, 702}, {7400, 680, 696},
    // Tuileries 3
    {-160, 510, 513}, {272, 506, 511}, {680, 506, 511}, {1400, 511, 516}, {1509, 512, 515},
    {2133, 503, 510}, {2289, 505, 509}, {2745, 507, 515}, {3021, 513, 519}, {3189, 513, 521},
    {3921, 513, 519}, {4077, 515, 519}, {4269, 517, 521}, {4966, 529, 536}, {5086, 531, 535},
    {5710, 517, 528}, {5866, 517, 526}, {6598, 521, 527}, {6874, 527, 527}, {7402, 516, 528},
    {7763, 515, 530}, {8123, 520, 535}, {8387, 531, 538}, {8663, 539, 540}, {10439, 535, 539},
    {11076, 543, 543}, {11412, 540, 543}, {12132, 545, 550}, {12360, 545, 549},
    // Cour Napoleon 4
    {-145, 704, 702}, {935, 701, 700}, {2772, 704, 705}, {4345, 712, 712},
    // Cour Napoleon 5
    {-165, 705, 706}, {171, 703, 704}, {400, 703, 702}, {952, 703, 704}, {1553, 703, 704},
    {1877, 707, 707}, {3115, 709, 708}, {4965, 705, 704},
    // Cour Napoleon 6
    {-125, 712, 711}, {3825, 711, 712},
    // Cour Napoleon 7
    {-140, 703, 702}, {2215, 703, 702}, {3825, 710, 708}, {5640, 712, 712},
    // Notre Dame 8
    {-160, 904, 905}, {1281, 893, 894}, {1749, 896, 894}, {2374, 897, 894}, {2998, 892, 888},
    {3563, 890, 885}, {3671, 890, 882}, {3947, 880, 873}, {4631, 847, 850}, {4859, 842, 845},
    {5316, 838, 837}, {5760, 830, 829},
    // Notre Dame 9
    {-125, 910, 911}, {176, 901, 903}, {308, 900, 899}, {921, 895, 893}, {1017, 894, 896},
    {1077, 896, 898}, {1209, 894, 902}, {2027, 886, 885}, {2207, 886, 883}, {2652, 881, 876},
    {3758, 866, 862}, {3890, 863, 861}, {4503, 847, 845}, {4587, 845, 844}, {5549, 837, 836},
    {5825, 832, 832},
    // Pantheon 10
    {-160, 3128, 3117}, {20, 3127, 3119}, {1112, 3137, 3133}, {1520, 3139, 3135}, {2060, 3136, 3132},
    {3644, 3140, 3135}, {3800, 3141, 3134}, {4904, 3134, 3126}, {5360, 3132, 3126},
    // Pantheon 11
    {-140, 3077, 3080}, {714, 3096, 3096}, {2640, 3124, 3125},
    // Pantheon 12
    {-120, 3134, 3142}, {0, 3135, 3143}, {361, 3144, 3139}, {877, 3144, 3136}, {1934, 3148, 3145},
    {2775, 3145, 3141}, {4541, 3148, 3146}, {4782, 3147, 3145}, {5707, 3147, 3141}, {6379, 3144, 3138},
    {6920, 3135, 3134},
    // Trocadero 13
    {-165, 3410, 3410}, {3765, 3410, 3410},
    // Trocadero 14
    {-135, 3419, 3420}, {1138, 3424, 3427}, {1870, 3424, 3427}, {2735, 3421, 3421},
    // Eiffel 15
    {-165, 699, 699}, {6365, 699, 699},
    // Eiffel 16
    {-125, 699, 699}, {5725, 699, 699},
    // Eiffel 17
    {-125, 699, 699}, {4725, 699, 699},
    // Sacre 18, 85 cm further from the rebuilt lower steps.
    {-115, 9678, 9679}, {-43, 9679, 9680}, {157, 9681, 9675}, {334, 9677, 9671}, {598, 9681, 9665},
    {1057, 9688, 9672}, {1858, 9689, 9673}, {2056, 9682, 9666}, {2320, 9680, 9657},
    {2615, 9677, 9654},
    // Invalides 19
    {-125, 1090, 1091}, {379, 1077, 1078}, {2000, 1086, 1087}, {3525, 1082, 1083},
    // Invalides 20
    {-125, 1100, 1102}, {224, 1070, 1073}, {260, 1069, 1070}, {3725, 1074, 1075},
    // Garnier 21
    {-87, 898, 898}, {778, 898, 898}, {1139, 900, 904}, {1763, 902, 905},
};
// clang-format on

inline Place position(const Course &c, Track path) {
    const float along = path.along, co = path.lane / c.radius;
    F2 side(-c.axis.y, c.axis.x);
    F2 at = c.start + c.axis * along + side * path.lane;
    F2 facing = glm::normalize(c.axis * path.dx + side * path.dy);
    int first = c.first, end = c.first + c.count - 1;
    while (first + 1 < end && ground[first + 1].station < 100.f * along)
        ++first;
    auto a = ground[first], b = ground[first + 1];
    float u = (100.f * along - a.station) / float(b.station - a.station);
    float v = .5f + .5f * co;
    float low = a.inner + u * (b.inner - a.inner), high = a.outer + u * (b.outer - a.outer);
    float h = (low + v * (high - low)) * .01f;
    float slope = ((1.f - v) * (b.inner - a.inner) + v * (b.outer - a.outer)) / (b.station - a.station);
    F2 rise = c.axis * slope + side * ((high - low) * .005f / c.radius);
    return {{at.x, h, at.y}, {facing.x, 0, facing.y}, {rise.x, 0, rise.y}};
}

inline Place locate(const Course &c, float d) {
    return position(c, track(c.length, c.radius, d));
}

inline float scaleFor(unsigned seed) {
    return .919f + .182f * float(unit(seed + 16));
}
inline float strideFor(unsigned seed) {
    return 1.30f + .125f * float(unit(seed + 17));
}
inline float phaseFor(double walk, unsigned seed) {
    double phase = walk / (scaleFor(seed) * strideFor(seed)) + unit(seed + 18);
    return float(phase - floor(phase));
}
inline F hipAt(float phase, Manner pose = {}) {
    if (pose.seated)
        return {.023f * pose.gaze + .061f * pose.lean, .544f - .031f * pose.flinch, .032f * pose.gesture};
    float offset = .018f * sinf(2.f * float(pi) * (phase + .14f));
    float bob = .024f * cosf(4.f * float(pi) * (phase - .27f));
    return {pose.moving * offset + .023f * pose.gaze + .061f * pose.lean,
            .902f + pose.moving * bob - .139f * pose.flinch, 0};
}
inline F headAt(F hip, Manner pose) {
    return hip + F(.024f * pose.gaze + .022f * pose.lean,
                   .692f - .031f * pose.flinch - (pose.phone ? .037f * pose.gesture : 0.f),
                   .07f + (pose.phone ? .052f * pose.gesture : 0.f));
}
inline bool hasUmbrella(unsigned seed, int weather, bool covered) {
    return weather == 1 && !covered && unit(seed + 5) < .59;
}
// Shared pose in unscaled local metres, including the raised umbrella arm.
struct Limbs {
    F socket, knee, ankle, shoulder, elbow, hand;
};
inline Limbs limbs(int i, F hip, float phase, float stride, F slope, bool umbrella, Manner pose) {
    float sign = i ? 1.f : -1.f;
    if (pose.seated) {
        F socket = hip + F(.115f * sign, 0, 0);
        F knee(.142f * sign, .509f, .438f), ankle(.145f * sign, .087f, .39f + .036f * sign);
        F shoulder = hip + F(sign * .195f, .489f, .045f);
        F hand(sign * .174f, .839f, .483f);
        if (i)
            hand = glm::mix(hand, headAt(hip, pose) + F(.063f, -.104f, .147f), pose.sip);
        else
            hand += pose.gesture * F(-.108f, .246f, -.087f);
        // Keep the elbows bent as the cup rises to the mouth.
        F axis = hand - shoulder;
        F bend = glm::normalize(glm::cross(axis, F(1, 0, 0)));
        F elbow = .5f * (hand + shoulder) - bend * sqrtf(max(0.f, .08f - .25f * glm::dot(axis, axis)));
        return {socket, knee, ankle, shoulder, elbow, hand};
    }
    float t = phase + i * .5f;
    t -= floorf(t);
    float swing = clamp((t - .57f) / .43f, 0.f, 1.f);
    float arc = sinf(float(pi) * swing);
    float advance = stride * (.285f - t + swing * swing * (3.f - 2.f * swing));
    // Feet settle parallel on the actual slope instead of freezing mid-stride.
    advance = std::lerp(.047f * sign, advance, pose.moving);
    arc *= pose.moving;
    float lateral = sign * (.118f - .026f * pose.moving);
    float floor = slope.x * lateral + slope.z * advance + .118f * arc * arc;
    F ankle(lateral, .087f + floor, advance);
    F socket = hip + F(lateral, 0, 0);
    F axis = ankle - socket;
    float bend = sqrtf(max(.0009f, .446f * .446f - .25f * glm::dot(axis, axis)));
    F knee = .5f * (ankle + socket) + glm::normalize(glm::cross(axis, F(1, 0, 0))) * bend;
    // The arm lags the opposite leg slightly. Keep segment lengths fixed
    // through the swing, including the transition into a resting stance.
    float pendulum = -pose.moving * pose.swing * cosf(2.f * float(pi) * (t - .05f));
    F shoulder = hip + F(sign * .195f, .489f + .012f * pendulum, .045f + .052f * pendulum);
    float upper = .114f * pendulum - .025f;
    float forearm = .106f * pendulum + .087f;
    F elbow = shoulder + F(sign * .06f, -sqrtf(.289f * .289f - upper * upper), upper);
    F hand = elbow + F(-sign * .017f, -sqrtf(.278f * .278f - forearm * forearm), forearm);
    float gesture = i ? 0.f : pose.gesture;
    // The umbrella occupies the positive-side hand throughout the pass.
    float shield = std::max(0.f, sign * (umbrella ? -std::abs(pose.shield) : pose.shield));
    if (gesture > 0 || shield > 0) {
        // Keep both arm segments at their physical length when raising
        // a phone or gesturing to the person walking alongside.
        F target = hip + (pose.phone ? F(-.10f, .445f, .39f)
                                     : F(-.32f + .11f * pose.gaze, .36f + .10f * pose.gesture, .465f));
        hand = glm::mix(hand, target, gesture);
        hand = glm::mix(hand, hip + F(sign * .14f, .72f, .30f), shield);
        F reach = hand - shoulder;
        F bendDir = glm::normalize(glm::cross(reach, F(-1, 0, 0)));
        F bent = .5f * (hand + shoulder) +
                 bendDir * sqrtf(max(0.f, .285f * .285f - .25f * glm::dot(reach, reach)));
        elbow = glm::mix(elbow, bent, float(sm(0., .35, gesture + shield)));
    }
    if (umbrella && i) {
        elbow = hip + F(.278f, .231f, .115f);
        hand = hip + F(.185f, .391f, .276f);
    }
    return {socket, knee, ankle, shoulder, elbow, hand};
}
inline float walkRange(int quality) {
    return quality == 2 ? 138.f : quality == 1 ? 93.f : 57.f;
}
inline bool nearCourse(const Course &c, F eye, float limit) {
    F2 delta = F2(eye.x, eye.z) - c.start;
    delta -= c.axis * clamp(glm::dot(delta, c.axis), 0.f, c.length);
    return glm::dot(delta, delta) <= sq(limit + c.radius);
}
inline void visit(F eye, double elapsed, float limit, bool race, auto callback, ActorRange routes = {}) {
    for (unsigned k = routes.first; k < min<unsigned>(routes.end, std::size(courses)); ++k) {
        if (race && k == 0)
            continue;
        const auto &c = courses[k];
        if (!nearCourse(c, eye, limit))
            continue;
        circuit(
            eye, elapsed, limit, c.length, c.radius, c.room, c.people, 6791 + k * 451, 31, unit(k + 313),
            1.09 + .37 * unit(928 + k * 13), k == 0, [&](Track path) { return position(c, path); }, callback,
            c.clearance);
    }
}
} // namespace ik::paris_walk

namespace ik::promenade {
// Off-line samples of the garden-side pavement from the Paris collision
// archive. Stations in decimetres in the Rivoli frame, heights in mm.
struct Sample {
    int16_t station, inner, outer;
};
struct Route {
    float start, end;
    int people, first, count;
    float clearance;
};
constexpr F origin{2911.326f, 0, -841.765f}, axis{.89396337f, 0, .44814004f},
    side{.44814004f, 0, -.89396337f};
constexpr float radius = .9f;
inline constexpr Route courses[]{
    {-378, -220, 18, 0, 93, 3.f}, {4, 28, 4, 93, 8, 5.f},         {39, 163, 14, 101, 50, 5.f},
    {190, 226, 5, 151, 8, 1.25f}, {257, 367, 12, 159, 43, 1.65f},
};
// clang-format off
inline constexpr Sample ground[]{
    {-3789, 6665, 6773}, {-3778, 6649, 6757}, {-3766, 6689, 6798}, {-3757, 6691, 6829}, {-3721, 6699, 6837},
    {-3707, 6703, 6882}, {-3684, 6779, 6958}, {-3667, 6833, 6960}, {-3648, 6809, 6906}, {-3631, 6760, 6858},
    {-3618, 6723, 6845}, {-3600, 6705, 6827}, {-3587, 6734, 6858}, {-3578, 6693, 6880}, {-3543, 6536, 6726},
    {-3533, 6623, 6693}, {-3526, 6688, 6759}, {-3495, 6912, 7049}, {-3489, 6938, 7057}, {-3469, 6907, 6967},
    {-3452, 6830, 6890}, {-3439, 6770, 6854}, {-3421, 6721, 6805}, {-3408, 6747, 6832}, {-3399, 6740, 6851},
    {-3363, 6712, 6823}, {-3349, 6703, 6888}, {-3327, 6807, 6992}, {-3310, 6878, 6975}, {-3290, 6831, 6849},
    {-3256, 6616, 6634}, {-3250, 6578, 6641}, {-3229, 6607, 6672}, {-3220, 6603, 6685}, {-3184, 6587, 6669},
    {-3171, 6581, 6740}, {-3148, 6703, 6864}, {-3140, 6747, 6865}, {-3131, 6773, 6866}, {-3114, 6738, 6890},
    {-3077, 6662, 6811}, {-3070, 6647, 6778}, {-3051, 6556, 6687}, {-3041, 6552, 6642}, {-3005, 6546, 6637},
    {-2992, 6544, 6708}, {-2969, 6668, 6835}, {-2961, 6712, 6835}, {-2952, 6738, 6835}, {-2933, 6710, 6729},
    {-2916, 6616, 6634}, {-2902, 6538, 6615}, {-2884, 6515, 6592}, {-2872, 6545, 6621}, {-2862, 6549, 6645},
    {-2827, 6562, 6657}, {-2813, 6567, 6729}, {-2790, 6689, 6852}, {-2780, 6740, 6852}, {-2773, 6770, 6850},
    {-2754, 6744, 6756}, {-2737, 6659, 6671}, {-2723, 6591, 6649}, {-2705, 6563, 6620}, {-2693, 6603, 6660},
    {-2684, 6600, 6690}, {-2648, 6588, 6679}, {-2634, 6583, 6757}, {-2611, 6717, 6890}, {-2594, 6799, 6892},
    {-2578, 6757, 6905}, {-2541, 6654, 6806}, {-2514, 6549, 6694}, {-2504, 6553, 6655}, {-2469, 6570, 6672},
    {-2455, 6577, 6739}, {-2433, 6685, 6847}, {-2430, 6700, 6850}, {-2415, 6754, 6844}, {-2397, 6721, 6746},
    {-2379, 6625, 6648}, {-2366, 6553, 6629}, {-2347, 6526, 6603}, {-2335, 6556, 6633}, {-2326, 6554, 6656},
    {-2290, 6542, 6645}, {-2276, 6538, 6710}, {-2253, 6649, 6818}, {-2236, 6713, 6814}, {-2226, 6698, 6765},
    {-2217, 6682, 6720}, {-2201, 6603, 6641}, {-2191, 6554, 6624}, {31, 6814, 6860}, {72, 6831, 6876},
    {91, 6820, 6867}, {108, 6832, 6851}, {170, 6767, 6785}, {262, 6728, 6736}, {268, 6727, 6716},
    {289, 6759, 6759}, {381, 6837, 6855}, {394, 6832, 6851}, {407, 6827, 6881}, {429, 6878, 6932},
    {447, 6902, 6912}, {465, 6902, 6852}, {483, 6843, 6794}, {497, 6799, 6797}, {536, 6818, 6803},
    {589, 6904, 6888}, {626, 6941, 6932}, {643, 6922, 6926}, {738, 6819, 6822}, {745, 6812, 6832},
    {786, 6885, 6905}, {796, 6901, 6892}, {823, 6847, 6889}, {885, 6700, 6742}, {894, 6705, 6721},
    {917, 6722, 6736}, {965, 6808, 6830}, {974, 6826, 6832}, {984, 6803, 6833}, {1002, 6791, 6776},
    {1037, 6681, 6667}, {1043, 6663, 6672}, {1073, 6700, 6703}, {1153, 6842, 6842}, {1169, 6820, 6843},
    {1180, 6815, 6819}, {1230, 6708, 6712}, {1252, 6732, 6726}, {1307, 6817, 6819}, {1332, 6853, 6843},
    {1342, 6848, 6845}, {1373, 6814, 6789}, {1383, 6815, 6790}, {1407, 6748, 6796}, {1422, 6706, 6754},
    {1431, 6713, 6729}, {1446, 6724, 6740}, {1500, 6829, 6846}, {1511, 6851, 6849}, {1521, 6826, 6843},
    {1538, 6810, 6779}, {1557, 6739, 6711}, {1569, 6694, 6707}, {1576, 6690, 6705}, {1610, 6689, 6693},
    {1639, 6711, 6726}, {1891, 6868, 6865}, {1981, 6873, 6875}, {2048, 6797, 6808}, {2057, 6803, 6796},
    {2228, 6759, 6755}, {2236, 6757, 6766}, {2255, 6746, 6615}, {2269, 6702, 6571}, {2561, 6858, 6930},
    {2575, 6877, 6942}, {2594, 6886, 6879}, {2613, 6882, 6998}, {2647, 6920, 7036}, {2654, 6923, 7007},
    {2674, 6838, 6922}, {2684, 6855, 6884}, {2772, 7008, 7041}, {2790, 7012, 7142}, {2886, 7307, 7439},
    {2892, 7323, 7417}, {2933, 7170, 7262}, {2945, 7134, 7137}, {2951, 7132, 7110}, {2971, 7124, 7155},
    {3005, 7084, 7115}, {3032, 7022, 7045}, {3041, 7038, 7021}, {3110, 7146, 7140}, {3131, 7154, 7130},
    {3150, 7150, 7204}, {3184, 7158, 7213}, {3211, 7118, 7159}, {3220, 7127, 7141}, {3255, 7161, 7176},
    {3269, 7175, 7214}, {3290, 7234, 7273}, {3300, 7262, 7242}, {3309, 7265, 7213}, {3326, 7270, 7116},
    {3345, 7163, 7010}, {3358, 7089, 7013}, {3361, 7089, 7013}, {3369, 7092, 7041}, {3390, 7181, 7130},
    {3399, 7195, 7168}, {3453, 7282, 7255}, {3481, 7295, 7299}, {3489, 7299, 7343}, {3658, 7415, 7470},
    {3667, 7451, 7495}, {3679, 7499, 7557},
};
// clang-format on
inline paris_walk::Place position(const Route &c, paris_walk::Track path) {
    float s = c.start + path.along, co = path.lane / radius;
    auto first = ground + c.first;
    auto b = std::lower_bound(first + 1, first + c.count - 1, 10.f * s,
                              [](Sample a, float station) { return a.station < station; });
    auto a = b - 1;
    float u = (10.f * s - a->station) / (b->station - a->station);
    float low = std::lerp(float(a->inner), float(b->inner), u);
    float high = std::lerp(float(a->outer), float(b->outer), u);
    float y = .001f * std::lerp(low, high, .5f + .5f * co);
    float slope = .01f * std::lerp(float(b->inner - a->inner), float(b->outer - a->outer), .5f + .5f * co) /
                  (b->station - a->station);
    F p = origin + s * axis + (-15.4f + .00089f * s - radius * co) * side + F(0, y, 0);
    F forward = glm::normalize(axis * path.dx + side * (.00089f * path.dx - path.dy));
    F gradient = axis * slope + side * ((low - high) * .0005f / radius);
    return {p, forward, gradient};
}

inline paris_walk::Place locate(const Route &c, float d) {
    return position(c, paris_walk::track(c.end - c.start, radius, d));
}

inline void visit(F eye, double elapsed, float limit, auto callback) {
    for (unsigned k = 0; k < std::size(courses); ++k) {
        const auto &c = courses[k];
        F delta = eye - origin;
        float along = glm::dot(delta, axis);
        if (abs(along - clamp(along, c.start, c.end)) > limit + radius ||
            abs(glm::dot(delta, side) + 15.4f) > limit + 2 || abs(eye.y - 7) > limit + 2)
            continue;
        paris_walk::circuit(
            eye, elapsed, limit, c.end - c.start, radius, .10f, c.people, 53831 + k * 1623, 31, unit(k + 814),
            1.07 + .42 * unit(5131 + k), false, [&](paris_walk::Track path) { return position(c, path); },
            callback, c.clearance);
    }
}
} // namespace ik::promenade

namespace ik::cycles {
// Same metre frame and 4.09 m garden-side strip as rivoliStreet.
// Signed stations in eighths of a metre, lane heights in millimetres.
// Sampled from the Paris collision surface at 12.5 cm, then simplified
// together to within 1 cm. The animation worker never queries the map.
struct Sample {
    int16_t station, west, east;
};
// clang-format off
inline constexpr Sample profile[]{
    {-3240, 6512, 6537}, {-3223, 6481, 6508}, {-3178, 6510, 6532}, {-3161, 6514, 6507}, {-3146, 6493, 6486},
    {-3115, 6450, 6561}, {-3110, 6463, 6536}, {-3099, 6433, 6476}, {-3074, 6422, 6430}, {-3067, 6419, 6452},
    {-3062, 6417, 6445}, {-3053, 6440, 6431}, {-3035, 6486, 6476}, {-3027, 6485, 6495}, {-2956, 6472, 6505},
    {-2931, 6466, 6475}, {-2924, 6465, 6503}, {-2919, 6464, 6495}, {-2909, 6484, 6481}, {-2884, 6527, 6531},
    {-2859, 6556, 6559}, {-2829, 6590, 6546}, {-2813, 6584, 6585}, {-2789, 6564, 6551}, {-2781, 6557, 6589},
    {-2776, 6553, 6579}, {-2766, 6570, 6559}, {-2748, 6601, 6592}, {-2741, 6596, 6604}, {-2712, 6579, 6585},
    {-2670, 6540, 6544}, {-2645, 6512, 6494}, {-2638, 6504, 6526}, {-2623, 6509, 6484}, {-2606, 6529, 6503},
    {-2598, 6523, 6512}, {-2536, 6477, 6473}, {-2527, 6458, 6468}, {-2502, 6433, 6409}, {-2495, 6426, 6434},
    {-2489, 6422, 6421}, {-2480, 6441, 6400}, {-2462, 6475, 6436}, {-2455, 6470, 6450}, {-2392, 6427, 6424},
    {-2384, 6408, 6422}, {-2359, 6386, 6359}, {-2352, 6381, 6383}, {-2346, 6378, 6374}, {-2337, 6404, 6356},
    {-2319, 6455, 6408}, {-2311, 6458, 6429}, {-2241, 6475, 6459}, {-2216, 6470, 6432}, {-2208, 6469, 6471},
    {-2204, 6468, 6463}, {-2193, 6493, 6446}, {-2177, 6531, 6484}, {-2169, 6527, 6503}, {-2098, 6480, 6470},
    {-2073, 6451, 6422}, {-2065, 6442, 6458}, {-2050, 6444, 6407}, {-2033, 6457, 6419}, {-2001, 6447, 6415},
    {-1962, 6438, 6438}, {-1955, 6424, 6443}, {-1930, 6403, 6394}, {-1922, 6397, 6420}, {-1918, 6394, 6410},
    {-1907, 6411, 6386}, {-1890, 6440, 6415}, {-1883, 6434, 6428}, {-1819, 6389, 6393}, {-1811, 6372, 6390},
    {-1787, 6352, 6338}, {-1779, 6346, 6365}, {-1775, 6343, 6357}, {-1764, 6368, 6337}, {-1747, 6410, 6380},
    {-1739, 6410, 6398}, {-1676, 6414, 6411}, {-1668, 6402, 6413}, {-1644, 6391, 6374}, {-1636, 6388, 6405},
    {-1631, 6386, 6397}, {-1621, 6410, 6381}, {-1604, 6453, 6423}, {-1595, 6457, 6443}, {-1526, 6475, 6464},
    {-1501, 6463, 6435}, {-1493, 6460, 6485}, {-1488, 6458, 6473}, {-1478, 6478, 6444}, {-1461, 6513, 6478},
    {-1453, 6515, 6494}, {-1391, 6532, 6515}, {-1381, 6518, 6518}, {-1358, 6491, 6478}, {-1350, 6482, 6513},
    {-1334, 6481, 6460}, {-1246, 6468, 6475}, {-1239, 6452, 6478}, {-1214, 6426, 6423}, {-1202, 6415, 6426},
    {-1191, 6437, 6419}, {-1175, 6471, 6453}, {-1167, 6451, 6470}, {-1148, 6399, 6418}, {-1143, 6406, 6405},
    {-1120, 6439, 6413}, {-1095, 6489, 6491}, {-1088, 6497, 6499}, {-1083, 6503, 6487}, {-1072, 6474, 6455},
    {-1064, 6457, 6489}, {-1059, 6452, 6483}, {-1048, 6481, 6468}, {-1030, 6527, 6517}, {-1024, 6528, 6534},
    {-953, 6552, 6569}, {-929, 6548, 6546}, {-921, 6547, 6583}, {-916, 6546, 6575}, {-905, 6565, 6552},
    {-881, 6598, 6594}, {-817, 6656, 6641}, {-809, 6643, 6645}, {-785, 6616, 6607}, {-778, 6608, 6637},
    {-773, 6602, 6628}, {-762, 6611, 6600}, {-745, 6626, 6615}, {-679, 6607, 6596}, {-667, 6587, 6589},
    {-642, 6543, 6530}, {-634, 6530, 6560}, {-629, 6522, 6548}, {-619, 6537, 6523}, {-595, 6560, 6557},
    {-541, 6545, 6539}, {-523, 6525, 6531}, {-499, 6500, 6484}, {-491, 6492, 6520}, {-486, 6487, 6510},
    {-475, 6514, 6492}, {-457, 6552, 6535}, {-388, 6565, 6581}, {-381, 6554, 6587}, {-356, 6539, 6547},
    {-348, 6535, 6577}, {-343, 6533, 6567}, {-332, 6560, 6555}, {-316, 6600, 6594}, {-308, 6600, 6613},
    {-245, 6603, 6633}, {-238, 6591, 6637}, {-213, 6585, 6596}, {-205, 6585, 6617}, {-200, 6585, 6613},
    {-189, 6619, 6604}, {-173, 6669, 6655}, {-165, 6669, 6679}, {-140, 6670, 6681}, {-111, 6670, 6730},
    {-101, 6688, 6757}, {-94, 6659, 6777}, {-61, 6632, 6645}, {-56, 6632, 6645}, {-46, 6668, 6644},
    {-30, 6724, 6700}, {-22, 6718, 6728}, {3, 6699, 6710}, {49, 6666, 6733}, {81, 6667, 6666},
    {86, 6668, 6670}, {97, 6703, 6680}, {114, 6755, 6735}, {121, 6747, 6757}, {134, 6732, 6752},
    {145, 6741, 6761}, {175, 6765, 6755}, {224, 6755, 6745}, {256, 6805, 6805}, {264, 6802, 6820},
    {338, 6759, 6783}, {359, 6760, 6757}, {372, 6761, 6760}, {383, 6784, 6760}, {400, 6819, 6796},
    {407, 6809, 6811}, {421, 6791, 6807}, {510, 6899, 6917}, {517, 6904, 6909}, {606, 6789, 6793},
    {614, 6789, 6811}, {622, 6762, 6828}, {652, 6712, 6718}, {670, 6703, 6680}, {717, 6697, 6677},
    {748, 6689, 6705}, {757, 6702, 6725}, {765, 6677, 6745}, {797, 6646, 6639}, {813, 6663, 6627},
    {829, 6691, 6656}, {841, 6677, 6664}, {860, 6694, 6681}, {900, 6739, 6759}, {908, 6720, 6775},
    {939, 6696, 6690}, {956, 6709, 6678}, {972, 6734, 6702}, {993, 6712, 6715}, {1043, 6802, 6805},
    {1052, 6798, 6820}, {1066, 6787, 6810}, {1079, 6744, 6800}, {1095, 6692, 6747}, {1115, 6673, 6681},
    {1127, 6662, 6670}, {1156, 6682, 6689}, {1187, 6750, 6767}, {1194, 6725, 6785}, {1226, 6689, 6672},
    {1231, 6681, 6666}, {1242, 6697, 6654}, {1258, 6720, 6675}, {1266, 6714, 6687}, {1290, 6709, 6681},
    {1321, 6706, 6710}, {1330, 6721, 6739}, {1337, 6693, 6763}, {1369, 6658, 6637}, {1374, 6653, 6633},
    {1386, 6684, 6627}, {1402, 6725, 6669}, {1409, 6727, 6687}, {1431, 6733, 6706}, {1471, 6785, 6740},
    {1496, 6773, 6739}, {1514, 6764, 6810}, {1528, 6819, 6866}, {1540, 6865, 6866}, {1571, 6867, 6869},
    {1586, 6867, 6869}, {1616, 6824, 6826}, {1624, 6830, 6815}, {1661, 6860, 6841}, {1751, 6866, 6833},
    {1814, 6808, 6808}, {1846, 6771, 6772}, {1894, 6766, 6790}, {1899, 6768, 6776}, {1933, 6693, 6685},
    {1941, 6678, 6692}, {1946, 6669, 6663}, {1974, 6697, 6683}, {2005, 6695, 6690}, {2053, 6708, 6772},
    {2117, 6706, 6748}, {2125, 6721, 6748}, {2196, 6870, 6907}, {2232, 6922, 6953}, {2291, 6933, 6964},
    {2323, 6945, 7087}, {2328, 6965, 7065}, {2339, 6946, 7013}, {2387, 6958, 6994}, {2409, 6972, 7000},
    {2471, 7057, 7080}, {2482, 7058, 7094}, {2526, 7040, 7076}, {2547, 7051, 7068}, {2567, 7060, 7084},
    {2618, 7145, 7153}, {2673, 7132, 7180}, {2690, 7126, 7174}, {2805, 7206, 7239}, {2863, 7223, 7256},
    {2898, 7236, 7288}, {2908, 7259, 7298}, {2911, 7248, 7300}, {2928, 7228, 7382}, {2960, 7213, 7264},
    {2983, 7213, 7252}, {2996, 7225, 7271}, {3047, 7339, 7384}, {3055, 7327, 7401}, {3097, 7262, 7336},
    {3112, 7269, 7313},
};
// clang-format on
constexpr F origin{2911.326f, 0, -841.765f}, axis{.89396337f, 0, .44814004f},
    side{.44814004f, 0, -.89396337f};
constexpr float west = -402, east = 386, length = east - west, radius = .95f;
constexpr double arc = pi * radius, half = length + arc;
inline F ground(float s, float lane) {
    auto b = std::lower_bound(std::begin(profile) + 1, std::end(profile) - 1, s * 8.f,
                              [](Sample a, float station) { return a.station < station; });
    auto a = b - 1;
    auto h = [&](Sample k) { return std::lerp(float(k.west), float(k.east), .5f + .5f * lane); };
    float y = .001f * std::lerp(h(*a), h(*b), (s * 8.f - a->station) / (b->station - a->station));
    return origin + axis * s + side * (-9.865f + .00089f * s - lane * radius) + F(0, y, 0);
}
inline F at(double distance) {
    double d = distance - 2. * half * floor(distance / (2. * half));
    float sign = d < half ? 1.f : -1.f;
    d -= d < half ? 0. : half;
    float angle = float(max(0., d - length) / radius);
    return ground(.5f * (west + east) +
                      sign * (float(min(d, double(length))) - .5f * length + radius * sinf(angle)),
                  sign * cosf(angle));
}

// Time is measured in metres at cruising speed. Ease to one quarter
// speed before each turn, then accelerate continuously down the straight.
constexpr double ramp = 16., straight = length + .75 * ramp, duration = straight + 4. * arc;
inline double progress(double t) {
    double lap = floor(t / duration);
    t -= lap * duration;
    auto start = [](double u) { return u * (.25 + .375 * u / ramp); };
    double d = t < ramp              ? start(t)
               : t < straight - ramp ? t - .375 * ramp
               : t < straight        ? length - start(straight - t)
                                     : length + .25 * (t - straight);
    return lap * half + d;
}

constexpr unsigned count = 58;
inline double cruiseClock(unsigned i, double seconds) {
    double stagger = .58 * (unit(i % count + 8371) - .5);
    return 5.2 * seconds + 2. * duration * (i + stagger + .5) / count;
}
// Personal cadence and an occasional slow approach to the gardens or a
// crossing. Taper both ends so the pace is continuous through the turns.
inline double chosenClock(unsigned i, double seconds) {
    const double u = cruiseClock(i, seconds);
    const double leg = floor(u / duration), s = u - leg * duration;
    if (s <= 32. || s >= length - 32.)
        return u;
    unsigned seed = paris_walk::tripKey(i % count, int64_t(leg) - 2 * int64_t(i / count));
    double rhythm = s * (.027 + .018 * unit(seed + 711)) + 2. * pi * unit(seed + 713);
    double pace = (1.3 + 1.7 * unit(seed + 715)) * sin(rhythm);
    double edge = sm(32., 90., s) * (1. - sm(length - 90., length - 32., s));
    unsigned stop = unsigned(unit(seed + 719) * 4.);
    if (stop < 3) {
        constexpr double places[]{-119., 14., 61.};
        double station = places[stop] + 4. * (unit(seed + 720) - .5);
        double at = (int64_t(leg) % 2 ? east - station : station - west) + .375 * ramp;
        pace -= (5. + 3. * unit(seed + 721)) * sm(at - 12., at + 6., s) * (1. - sm(at + 6., at + 58., s));
    }
    return u + edge * pace;
}
inline double distanceAt(unsigned i, double seconds) {
    // At most 14 m of relative clock variation. Two successive base gaps
    // exceed 39 m, so a single look-ahead covers the entire possible queue.
    const double chosen = chosenClock(i, seconds);
    const double limit = chosenClock(i + 1, seconds) - 8.;
    const double blend = max(0., 2. - abs(chosen - limit));
    return progress(min(chosen, limit) - .125 * blend * blend);
}
// Only the upper body can move away from an approaching aircraft. Both
// the drawn rider and contact probes sample the same pose at this instant.
inline F2 response(F p, F forward, unsigned index, double t, const paris_walk::Aircraft &aircraft) {
    if (!aircraft.airborne || glm::dot(aircraft.position - p, aircraft.position - p) > 34.f * 34.f)
        return {};
    double speed = (distanceAt(index, t + step) - distanceAt(index, t)) / step;
    auto reaction = paris_walk::react({p, forward, {}, speed}, aircraft, index + 237, false);
    return {reaction.lean, reaction.flinch};
}
// Cull and select visual detail at the path sample. The actual frame sits
// halfway between the wheel contacts, which can differ slightly on slopes.
inline bool nearTrack(F eye, float limit) {
    F delta = eye - origin;
    return abs(glm::dot(delta, side) + 9.865f) <= limit + 2 &&
           abs(glm::dot(delta, axis)) <= limit + 405 && abs(eye.y - 8) <= limit + 2;
}
inline void visitWithDistance(F eye, double seconds, float limit, auto callback, ActorRange riders = {}) {
    if (!nearTrack(eye, limit))
        return;
    for (unsigned i = riders.first; i < min(count, riders.end); ++i) {
        double d = distanceAt(i, seconds);
        F p = at(d), q = p - eye;
        float d2 = glm::dot(q, q);
        if (d2 > limit * limit)
            continue;
        F front = at(d + .53), rear = at(d - .53);
        F forward = glm::normalize((front - rear) * F(1, 0, 1));
        p.y = .5f * (front.y + rear.y);
        F gradient = forward * ((front.y - rear.y) / 1.06f);
        callback(p, forward, gradient, d, i, d2);
    }
}
inline void visit(F eye, double seconds, float limit, auto callback) {
    visitWithDistance(eye, seconds, limit, [&](F p, F forward, F gradient, double d, unsigned i, float) {
        callback(p, forward, gradient, d, i);
    });
}
} // namespace ik::cycles
