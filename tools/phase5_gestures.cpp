// IKAROS · original poses, offline only. See docs/v68/gestes.md.
// The game reads the sampled controls, without ozz headers or libraries.
#include <ozz/animation/offline/animation_builder.h>
#include <ozz/animation/offline/raw_animation.h>
#include <ozz/animation/offline/raw_skeleton.h>
#include <ozz/animation/offline/skeleton_builder.h>
#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/local_to_model_job.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/animation/runtime/skeleton.h>
#include <ozz/base/maths/soa_transform.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
using namespace ozz::animation;
using namespace ozz::math;
using offline::RawAnimation;
using offline::RawSkeleton;

enum Joint {
    Pelvis,
    Chest,
    Head,
    LShoulder,
    LElbow,
    LHand,
    RShoulder,
    RElbow,
    RHand,
    LHip,
    LKnee,
    LFoot,
    RHip,
    RKnee,
    RFoot,
    Count
};
struct Bone {
    const char *name;
    int parent;
    Float3 offset;
};
// Neutral stance, metres. +Z points towards the table.
const Bone bones[]{{"pelvis", -1, {0, .902, 0}},
                   {"chest", Pelvis, {0, .155, 0}},
                   {"head", Chest, {0, .537, .07}},
                   {"shoulder.L", Chest, {-.195, .334, .045}},
                   {"elbow.L", LShoulder, {0, -.283, 0}},
                   {"hand.L", LElbow, {0, -.283, 0}},
                   {"shoulder.R", Chest, {.195, .334, .045}},
                   {"elbow.R", RShoulder, {0, -.283, 0}},
                   {"hand.R", RElbow, {0, -.283, 0}},
                   {"hip.L", Pelvis, {-.092, 0, 0}},
                   {"knee.L", LHip, {0, -.456, 0}},
                   {"foot.L", LKnee, {0, -.456, 0}},
                   {"hip.R", Pelvis, {.092, 0, 0}},
                   {"knee.R", RHip, {0, -.456, 0}},
                   {"foot.R", RKnee, {0, -.456, 0}}};
static_assert(std::size(bones) == Count);

void build(RawSkeleton::Joint::Children &level, int parent) {
    for (int i = 0; i < Count; ++i) {
        if (bones[i].parent != parent)
            continue;
        auto &joint = level.emplace_back();
        joint.name = bones[i].name;
        joint.transform = Transform::identity();
        joint.transform.translation = bones[i].offset;
        build(joint.children, i);
    }
}
Quaternion pitch(float radians) {
    return Quaternion::FromAxisAngle(Float3::x_axis(), radians);
}
Quaternion yaw(float radians) {
    return Quaternion::FromAxisAngle(Float3::y_axis(), radians);
}
using Pose = std::array<Transform, Count>;
// Author the bends at the keys only. Ozz interpolates local rotations and
// composes the bones before we read the foot and wrist in model space.
void bend(Pose &p, Joint root, Float3 delta, float angle, float side) {
    float length = -bones[root + 1].offset.y;
    float d = std::hypot(delta.y, delta.z);
    if (d > 2 * length)
        throw std::runtime_error("Unreachable joint key");
    float half = side * std::acos(d / (2 * length));
    float aim = std::atan2(delta.z, -delta.y);
    p[root].rotation = pitch(-aim - half);
    p[root + 1].rotation = pitch(2 * half);
    p[root + 2].rotation = pitch(aim - half - angle);
    p[root + 1].translation.x = p[root + 2].translation.x = .5f * delta.x;
}
Pose neutral(float height = .902f, float foot = 0.f) {
    Pose p;
    for (int i = 0; i < Count; ++i) {
        p[i] = Transform::identity();
        p[i].translation = bones[i].offset;
    }
    p[Pelvis].translation.y = height;
    for (auto hip : {LHip, RHip})
        bend(p, hip, {0, .087f - height, foot}, 0, 1);
    return p;
}

struct Clip {
    RawAnimation raw;
    explicit Clip(const char *name, float duration) {
        raw.name = name;
        raw.duration = duration;
        raw.tracks.resize(Count);
    }
    void add(float u, const Pose &pose) {
        for (int i = 0; i < Count; ++i) {
            auto &t = raw.tracks[i];
            t.translations.push_back({u * raw.duration, pose[i].translation});
            t.rotations.push_back({u * raw.duration, pose[i].rotation});
        }
    }
};
using Frame = std::array<Float4x4, Count>;
Float3 column(const Float4x4 &m, int c) {
    auto v = m.cols[c];
    return {GetX(v), GetY(v), GetZ(v)};
}
float tilt(const Float4x4 &m) {
    return std::asin(std::clamp(column(m, 2).y, -1.f, 1.f));
}
float turn(const Float4x4 &m) {
    auto front = column(m, 2);
    return std::atan2(front.x, front.z);
}
void sample(const Skeleton &skeleton, const Clip &clip, auto emit) {
    if (!clip.raw.Validate())
        throw std::runtime_error("Invalid motion keys");
    const auto motion = offline::AnimationBuilder{}(clip.raw);
    if (!motion || motion->num_tracks() != Count)
        throw std::runtime_error("AnimationBuilder failed");
    SamplingJob::Context context(Count);
    SoaTransform local[(Count + 3) / 4];
    Frame frame;
    SamplingJob sample;
    sample.context = &context;
    sample.animation = motion.get();
    sample.output = ozz::make_span(local);
    LocalToModelJob model;
    model.skeleton = &skeleton;
    model.input = sample.output;
    model.output = ozz::make_span(frame);
    constexpr int steps = 32;
    std::cout << "inline constexpr glm::vec4 " << clip.raw.name.c_str() << "[]{\n";
    for (int i = 0; i <= steps; ++i) {
        float t = float(i) / steps;
        sample.ratio = t;
        if (!sample.Run() || !model.Run())
            throw std::runtime_error("Ozz pose sampling failed");
        auto key = emit(frame, t);
        std::cout << "    {";
        for (int k = 0; k < 4; ++k) {
            float value = key[k];
            if (!std::isfinite(value))
                throw std::runtime_error("Non-finite pose channel");
            std::cout << (k ? ", " : "") << (std::abs(value) < .00005f ? 0.f : value) << 'f';
        }
        std::cout << "},\n";
    }
    std::cout << "};\n";
    std::cerr << clip.raw.name.c_str() << ": " << clip.raw.tracks.front().rotations.size() << " keys, "
              << steps + 1 << " samples\n";
}
using Controls = std::array<float, 4>;
void step(const Skeleton &s) {
    // Release, toe clearance, heel lead and landing of one free foot.
    Clip clip("freeFoot", .43f);
    constexpr float stride = 1.36f, reach = .285f * stride;
    struct Key {
        float time, outward, height, z, angle;
    };
    for (Key k : {Key{0, 0, 0, -reach, 0},
                  {.0625, .001, .012, -.412, -.048},
                  {.1875, .007, .063, -.39, -.21},
                  {.375, .017, .127, -.19, -.25},
                  {.5625, .020, .11, .08, .025},
                  {.75, .013, .067, .331, .181},
                  {.90625, .003, .022, .415, .121},
                  {1, 0, 0, reach, 0}}) {
        auto p = neutral();
        bend(p, LHip, {-k.outward, k.height + .087f - .902f, k.z}, k.angle, 1);
        clip.add(k.time, p);
    }
    sample(s, clip, [](const Frame &f, float t) {
        auto foot = column(f[LFoot], 3);
        if (t == 0 || t == 1)
            return Controls{t, 0, 0, 0}; // pin the exact stance after half-float compression
        return Controls{(foot.z + reach) / stride + .43f * t, foot.y - .087f, tilt(f[LFoot]),
                        -foot.x - .092f};
    });
}

void brake(const Skeleton &s) {
    // Arms settle before the head finishes turning towards a destination.
    Clip clip("braking", .86f);
    struct Key {
        float time, swing, gaze, nod, lean;
    };
    for (Key k : {Key{0, .4, 0, 0, 0},
                  {.25, .257, .079, .023, .025},
                  {.5, .135, .312, .046, .048},
                  {.75, .035, .525, .019, .012},
                  {1, 0, .59, 0, 0}}) {
        auto p = neutral();
        p[Chest].rotation = pitch(k.lean);
        p[Head].rotation = pitch(-k.lean) * yaw(k.gaze) * pitch(k.nod);
        p[LShoulder].rotation = pitch(k.swing - k.lean);
        p[RShoulder].rotation = pitch(-k.swing - k.lean);
        clip.add(k.time, p);
    }
    sample(s, clip, [](const Frame &f, float t) {
        if (t == 0 || t == 1)
            return Controls{1 - t, .59f * t, 0, 0};
        return Controls{tilt(f[RShoulder]) / .4f, turn(f[Head]), -tilt(f[Head]), column(f[Head], 3).z - .07f};
    });
}

void seat(const Skeleton &s) {
    Clip clip("sitting", 1.4f);
    struct Key {
        float time, height, lean, lowerArm;
    };
    for (Key k : {Key{0, .902, 0, 0},
                  {.125, .898, .048, .12},
                  {.25, .86, .123, .36},
                  {.5, .70, .171, .78},
                  {.6875, .574, .108, 1.03},
                  {.8125, .544, .038, 1.14},
                  {.9375, .544, .006, 1.19},
                  {1, .544, 0, 1.2}}) {
        float depth = .14f * (1 + k.time * k.time * (3 - 2 * k.time));
        auto p = neutral(k.height, depth);
        p[Chest].rotation = pitch(k.lean);
        p[Head].rotation = pitch(-.32f * k.lean);
        p[RShoulder].rotation = pitch(-k.lean);
        p[RElbow].rotation = pitch(-k.lowerArm);
        clip.add(k.time, p);
    }
    sample(s, clip, [](const Frame &f, float t) {
        if (t == 0 || t == 1)
            return Controls{t, 0, 0, t};
        return Controls{std::clamp((.902f - column(f[Pelvis], 3).y) / .358f, 0.f, 1.f),
                        column(f[Head], 3).z - .07f, -tilt(f[Head]), tilt(f[RHand]) / 1.2f};
    });
}

void drink(const Skeleton &s) {
    // Right hand approaches the handle before the cup leaves the saucer.
    Clip clip("drinking", 1.14f);
    struct Key {
        float time, x, height, z, angle;
    };
    for (Key k : {Key{0, .264, .836, .362, 0},
                  {.125, .235, .856, .423, 0},
                  {.21875, .183, .842, .48, 0},
                  {.25, .174, .839, .483, 0},
                  {.3125, .174, .839, .483, 0},
                  {.4375, .169, .922, .469, 0},
                  {.625, .135, 1.012, .393, 0},
                  {.8125, .07, 1.107, .267, .018},
                  {.90625, .048, 1.119, .232, .116},
                  {1, .048, 1.137, .227, .336}}) {
        auto p = neutral(.544f, .28f);
        bend(p, RShoulder, {k.x - .195f, k.height - 1.033f, k.z - .045f}, k.angle, -1);
        clip.add(k.time, p);
    }
    sample(s, clip, [](const Frame &f, float) {
        auto hand = column(f[RHand], 3);
        return Controls{hand.x, hand.y, hand.z, std::max(0.f, tilt(f[RHand]))};
    });
}
} // namespace

int main() try {
    RawSkeleton rig;
    build(rig.roots, -1);
    auto skeleton = offline::SkeletonBuilder{}(rig);
    if (!skeleton || skeleton->num_joints() != Count)
        throw std::runtime_error("SkeletonBuilder failed");
    for (int i = 0; i < Count; ++i)
        if (std::string_view(skeleton->joint_names()[i]) != bones[i].name ||
            skeleton->joint_parents()[i] != bones[i].parent)
            throw std::runtime_error("Unexpected skeleton order");
    std::cerr << Count << " joints\n";
    std::cout << "// Original IKAROS poses sampled by tools/phase5_gestures.cpp with ozz-animation 0.16.0.\n"
              << "// clang-format off\n"
              << std::fixed << std::setprecision(5);
    step(*skeleton);
    brake(*skeleton);
    seat(*skeleton);
    drink(*skeleton);
    std::cout << "// clang-format on\n";
    return std::cout ? 0 : 1;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
