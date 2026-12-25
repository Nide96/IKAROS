#pragma once
#include "world.hpp"

namespace ik::gpu::street {
// Native-resolution inspection after the last timed interval. A small
// travelling shot keeps the subject legible without steering the drone or
// changing the path used by the four performance baselines.
enum class Pass { Rivoli, Seine, Perth };
struct View {
    Pass pass;
    const char *name;
    int weather;
    double start;
    int frames, capture;
    F eye, target, travel;
    float fov;
    int approach = -1, drink = -1;
    F camera(int frame) const {
        return eye + float(sm(0, frames - 1, frame) - sm(0, frames - 1, capture)) * travel;
    }
};
inline constexpr View views[]{{Pass::Rivoli,
                               "gare-est",
                               0,
                               9.5,
                               245,
                               90,
                               {5120.7790f, 20.78f, -2240.7173f},
                               {5119.8503f, 20.26f, -2243.6321f},
                               {-.45f, -.21f, -.31f},
                               47.f},
                              {Pass::Seine,
                               "retrouvailles",
                               0,
                               42.5,
                               220,
                               135,
                               {4238.48f, 11.02f, -581.17f},
                               {4237.16f, 9.95f, -576.76f},
                               {1.38f, -.48f, .44f},
                               41.f},
                              {Pass::Seine,
                               "innocents",
                               0,
                               13.,
                               456,
                               195,
                               {4279.2266f, 9.92f, -377.993f},
                               {4276.17f, 9.56f, -379.54f},
                               {-.54f, -.24f, .44f},
                               41.f,
                               42,
                               420},
                              {Pass::Perth,
                               "murray",
                               0,
                               44.,
                               235,
                               120,
                               {345.1418f, 17.6362f, -798.2676f},
                               {346.8502f, 16.0262f, -793.1547f},
                               {1.55f, -.4f, .42f},
                               39.f},
                              {Pass::Perth,
                               "quay-pluie",
                               1,
                               2.5,
                               264,
                               208,
                               {37.57f, 3.83f, -127.36f},
                               {37.92f, 3.46f, -124.f},
                               {.9f, -.34f, .45f},
                               44.f},
                              {Pass::Perth,
                               "quay-cafe",
                               0,
                               22.65,
                               162,
                               81,
                               {44.26f, 3.70f, -127.02f},
                               {44.21f, 3.42f, -124.f},
                               {-.53f, -.08f, .48f},
                               33.f}};
// The wide shots hold the same camera as the exit turns green. The two
// low passes show the separate cycle lane and the two-way crossing.
inline constexpr View corridors[]{{Pass::Rivoli,
                                   "sebastopol-priorite",
                                   0,
                                   55.8,
                                   320,
                                   144,
                                   {4303.25f, 14.4f, -266.7f},
                                   {4311.5f, 10.f, -268.f},
                                   {2.2f, -1.15f, .85f},
                                   49.f,
                                   -1,
                                   244},
                                  {Pass::Seine,
                                   "sebastopol-file",
                                   0,
                                   31.5,
                                   550,
                                   150,
                                   {4316.25f, 28.5f, -247.f},
                                   {4320.5f, 10.f, -275.f},
                                   {},
                                   52.f,
                                   -1,
                                   510},
                                  {Pass::Perth,
                                   "walcott-traversee",
                                   0,
                                   42.,
                                   318,
                                   156,
                                   {844.f, 36.4f, -3616.7f},
                                   {852.5f, 33.25f, -3607.7f},
                                   {3.8f, -.5f, 2.4f},
                                   47.f,
                                   -1,
                                   276},
                                  {Pass::Perth,
                                   "walcott-file",
                                   0,
                                   51.,
                                   605,
                                   174,
                                   {954.5f, 49.f, -3497.9f},
                                   {914.f, 33.f, -3547.1f},
                                   {},
                                   49.f,
                                   -1,
                                   564}};
} // namespace ik::gpu::street
