#pragma once
#include "pedestrian.hpp"
#include "gesture_pose.hpp"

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
    bool covered = false;
};
struct Knot {
    // Centimetres along the axis and heights at -radius and +radius.
    int16_t station, inner, outer;
};
// clang-format off
inline constexpr Course courses[]{
    {{2779.5814302f, -916.7919777f}, {0.8940009f, 0.4480652f}, 123, 0.61f, 12, 0, 28, .8f, 5.f, true}, // Arcades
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
    {{3913.11516f, -3236.47772f}, {.99762059f, -.06894317f}, 28.724f, 1.15f, 6, 177, 10, .35f}, // Sacre
    {{1644.2025898f, 69.6903214f}, {0.9963897f, 0.0848977f}, 34, 1.25f, 6, 187, 4}, // Invalides
    {{1645.5833352f, 41.7065129f}, {0.9963897f, 0.0848977f}, 36, 1.25f, 7, 191, 4}, // Invalides
    {{3076.5656765f, -1580.3116576f}, {0.9925812f, -0.1215833f}, 16.7630546f, 0.87f, 4, 195, 4}, // Garnier
    // Keep the crossing, stair landings and the edge of the light wells clear.
    {{3940.094781f, -614.136457f}, {0.9421529f, 0.3351835f}, 76, 1.34f, 15, 199, 3}, // Jardin ouest
    {{4025.813932f, -583.587650f}, {0.9421529f, 0.3351835f}, 114, 1.40f, 19, 202, 3}, // Promenade
    {{4020.518036f, -673.122056f}, {0.9421529f, 0.3351835f}, 62, 1.17f, 12, 205, 3, .32f}, // René-Cassin
    {{4100.388656f, -614.796791f}, {-0.3351835f, 0.9421529f}, 45, 1.04f, 9, 208, 2}, // Prairie est
    {{4205.564018f, -519.002308f}, {0.9421529f, 0.3351835f}, 41, 1.35f, 11, 210, 2, .8f, 5.f, true}, // Lescot
    {{4168.801862f, -546.940522f}, {0.9421529f, 0.3351835f}, 29, 1.27f, 8, 212, 2, .6f, 4.f, true}, // Patio
    {{4159.374971f, -571.161367f}, {0.9421529f, 0.3351835f}, 25, 1.02f, 7, 214, 2, .4f, 4.f, true}, // Galerie
    // Beaubourg. Same local frame and slope as the rebuilt Piazza.
    {{4536.899660f, -445.572061f}, {-0.34595331f, 0.93825173f}, 95, 1.19f, 16, 216, 8, .54f}, // Haut de la Piazza
    {{4540.230669f, -435.817351f}, {0.93825173f, 0.34595331f}, 29, 1.15f, 8, 224, 7, .54f}, // Piazza nord
    {{4518.781564f, -377.645744f}, {0.93825173f, 0.34595331f}, 32, 1.21f, 9, 231, 7, .54f}, // Piazza sud
    {{4564.918688f, -416.056234f}, {-0.34595331f, 0.93825173f}, 45, 1.21f, 10, 238, 4, .54f}, // Forum
    {{4514.677254f, -357.842849f}, {0.93825173f, 0.34595331f}, 29, 1.13f, 8, 242, 7, .54f}, // Saint-Merri
    {{4516.042438f, -280.372402f}, {-0.47503165f, 0.87996871f}, 49, 1.24f, 11, 249, 2, .54f}, // IRCAM
    {{4499.945826f, -237.923620f}, {0.87996871f, 0.47503165f}, 16, 1.23f, 6, 251, 2, .54f}, // Stravinsky sud
    {{4521.127597f, -285.582119f}, {0.87996871f, 0.47503165f}, 21, 1.22f, 7, 253, 2, .54f}, // Stravinsky nord
    {{4575.185249f, -468.758774f}, {-0.34595331f, 0.93825173f}, 13, 1.22f, 6, 255, 2, .54f}, // Atelier
    {{4536.548356f, -424.385353f}, {0.93825173f, 0.34595331f}, 19, 1.25f, 5, 257, 7, .54f}, // Esplanade
    // Saint-Jacques, Châtelet and the west basin.
    {{4263.656738f, -399.481262f}, {0.92866464f, 0.37092047f}, 15, 1.110f, 7, 264, 2, .24f}, // Innocents nord
    {{4255.275282f, -379.035674f}, {0.92866464f, 0.37092047f}, 15, 1.170f, 7, 266, 2, .24f}, // Innocents sud
    {{4258.325195f, -396.485168f}, {-0.37092047f, 0.92866464f}, 12, 1.090f, 6, 268, 2, .24f}, // Innocents ouest
    {{4199.567519f, -28.300133f}, {0.99428096f, 0.10679594f}, 10, 1.120f, 5, 270, 4, .24f}, // Palmier sud
    {{4205.805232f, -53.769632f}, {0.99428096f, 0.10679594f}, 8, 1.050f, 4, 274, 4, .24f}, // Palmier nord
    {{4321.328442f, -87.367566f}, {0.93015520f, 0.36716658f}, 11, 0.775f, 5, 278, 2, .24f}, // Saint-Jacques parvis
    {{4324.308121f, -100.853446f}, {-0.36716658f, 0.93015520f}, 11, 0.782f, 5, 280, 2, .24f}, // Saint-Jacques ouest
    {{2514.427433f, -870.242149f}, {-0.95058237f, 0.31047247f}, 17, 0.686f, 7, 282, 2, .24f}, // Octogone 1
    {{2488.832823f, -857.024379f}, {-0.42993358f, 0.90286052f}, 14, 0.686f, 4, 284, 2, .24f}, // Octogone 2
    {{2481.077137f, -829.928779f}, {0.31398414f, 0.94942823f}, 16, 0.686f, 6, 286, 2, .24f}, // Octogone 3
    {{2495.178866f, -804.256704f}, {0.90618314f, 0.42288547f}, 12, 0.686f, 3, 288, 2, .24f}, // Octogone 4
    {{2519.897904f, -797.111420f}, {0.94794012f, -0.31844863f}, 15, 0.686f, 5, 290, 2, .24f}, // Octogone 5
    {{2546.284159f, -810.736262f}, {0.43737638f, -0.89927854f}, 12, 0.686f, 4, 292, 2, .24f}, // Octogone 6
    {{2553.679426f, -836.800500f}, {-0.32075243f, -0.94716307f}, 13, 0.686f, 5, 294, 2, .24f}, // Octogone 7
    {{2539.682504f, -862.226543f}, {-0.89520766f, -0.44564923f}, 16, 0.686f, 6, 296, 2, .24f}, // Octogone 8
    {{2918.863116f, -646.100492f}, {-0.23548138f, 0.97187886f}, 8, 0.731f, 4, 298, 2, .24f}, // Grand Rond 1
    {{2905.487758f, -625.904235f}, {-0.95941247f, 0.28200658f}, 9, 0.731f, 3, 300, 2, .24f}, // Grand Rond 2
    {{2881.191867f, -626.903568f}, {-0.72393109f, -0.68987229f}, 10, 0.731f, 5, 302, 2, .24f}, // Grand Rond 3
    {{2869.665143f, -649.274968f}, {0.23548138f, -0.97187886f}, 9, 0.731f, 4, 304, 2, .24f}, // Grand Rond 4
    {{2883.637948f, -670.098168f}, {0.95941247f, -0.28200658f}, 8, 0.731f, 3, 306, 3, .24f}, // Grand Rond 5
    {{2907.092168f, -669.302768f}, {0.72393109f, 0.68987229f}, 11, 0.731f, 5, 309, 2, .24f}, // Grand Rond 6
    // Sainte-Chapelle, République and Bourse de Commerce.
    {{4023.062314f, 179.348133f}, {-0.52070199f, 0.85373851f}, 12, 1.173f, 6, 311, 2, .24f}, // Parvis ouest
    {{4021.629705f, 197.039777f}, {0.85373851f, 0.52070199f}, 29, 1.100f, 9, 313, 2, .24f}, // Sainte-Chapelle sud
    {{4064.547335f, 203.209459f}, {-0.52070199f, 0.85373851f}, 14, 1.039f, 6, 315, 2, .24f}, // Chevet
    {{5426.949822f, -1158.404839f}, {-0.66249224f, 0.74906878f}, 19, 1.167f, 8, 317, 2, .24f}, // République ouest
    {{5449.638762f, -1138.147359f}, {-0.66249224f, 0.74906878f}, 19, 1.280f, 7, 319, 2, .24f}, // République est
    {{5413.557818f, -1139.931367f}, {0.74906878f, 0.66249224f}, 26, 1.178f, 10, 321, 2, .24f}, // Lion
    {{5427.902327f, -1162.002604f}, {0.74906878f, 0.66249224f}, 32, 1.200f, 12, 323, 2, .24f}, // Marianne
    {{5429.276522f, -1166.071131f}, {0.74906878f, 0.66249224f}, 37, 1.190f, 9, 325, 2, .24f}, // Esplanade nord
    {{5420.228108f, -1165.440353f}, {-0.66249224f, 0.74906878f}, 19, 0.930f, 6, 327, 2, .24f}, // Bancs
    {{5383.075139f, -1185.546055f}, {0.74906878f, 0.66249224f}, 32, 1.290f, 10, 329, 2, .24f}, // Pavillon ouest
    {{5459.933138f, -1111.510360f}, {0.74906878f, 0.66249224f}, 49, 1.370f, 13, 331, 2, .24f}, // Esplanade est
    {{3925.945846f, -625.643721f}, {-0.32809072f, 0.94464622f}, 13, 0.973f, 7, 333, 2, .24f}, // Bourse 1
    {{3916.031022f, -605.139982f}, {-0.82068008f, 0.57138796f}, 16, 0.973f, 4, 335, 2, .24f}, // Bourse 2
    {{3893.727149f, -593.542934f}, {-0.99979755f, -0.02012108f}, 14, 0.973f, 8, 337, 2, .24f}, // Bourse 3
    {{3869.866160f, -597.250493f}, {-0.79702634f, -0.60394455f}, 14, 0.973f, 7, 339, 2, .24f}, // Bourse 4
    {{3852.596553f, -614.753649f}, {-0.28981815f, -0.95708173f}, 13, 0.973f, 5, 341, 2, .24f}, // Bourse 5
    {{3847.639320f, -637.491166f}, {0.32809072f, -0.94464622f}, 16, 0.973f, 8, 343, 2, .24f}, // Bourse 6
    {{3860.203998f, -659.947100f}, {0.82068008f, -0.57138796f}, 13, 0.973f, 3, 345, 2, .24f}, // Bourse 7
    {{3880.277054f, -670.707187f}, {0.99979755f, 0.02012108f}, 16, 0.973f, 6, 347, 2, .24f}, // Bourse 8
    {{3904.739327f, -667.281479f}, {0.79702634f, 0.60394455f}, 15, 0.973f, 6, 349, 2, .24f}, // Bourse 9
    {{3922.552356f, -648.997810f}, {0.28981815f, 0.95708173f}, 12, 0.973f, 4, 351, 2, .24f}, // Bourse 10
    // Saint-Michel, Saint-Germain-l’Auxerrois, the Palais-Royal and the Luxembourg.
    {{3943.774065f, 426.875652f}, {0.82801620f, 0.56070418f}, 11, 0.893f, 6, 353, 2, .24f}, // Saint-Michel
    {{3945.344741f, 423.539587f}, {0.82801620f, 0.56070418f}, 10, 0.790f, 4, 355, 2, .24f}, // Place Saint-Michel
    {{3733.753163f, -283.490850f}, {-0.20056539f, 0.97968032f}, 19, 1.023f, 8, 357, 2, .24f}, // Parvis des écoles
    {{3739.951629f, -305.341654f}, {-0.20056539f, 0.97968032f}, 17, 1.048f, 6, 359, 2, .24f}, // Beffroi du Louvre, 0.80 m east of the raised kerb
    {{3445.654174f, -719.202792f}, {0.94205730f, 0.33545201f}, 35, 0.546f, 10, 361, 2, .24f}, // Deux Plateaux
    {{3449.952648f, -731.211688f}, {0.94205730f, 0.33545201f}, 34, 0.516f, 8, 363, 2, .24f}, // Cour d’honneur
    {{3458.532378f, -770.557398f}, {0.94205730f, 0.33545201f}, 45, 1.016f, 11, 365, 2, .24f}, // Galerie d’Orléans
    {{3453.222128f, -760.277061f}, {0.94205730f, 0.33545201f}, 48, 1.022f, 9, 367, 2, .24f}, // Verrières
    {{3506.129404f, -863.092620f}, {0.94205730f, 0.33545201f}, 17, 0.938f, 7, 369, 2, .24f}, // Bassin sud
    {{3518.060675f, -896.906520f}, {0.94205730f, 0.33545201f}, 18, 1.023f, 8, 371, 2, .24f}, // Bassin nord
    {{3523.839234f, -847.444105f}, {-0.33545201f, 0.94205730f}, 48, 0.850f, 10, 373, 2, .24f}, // Allée du Palais-Royal
    {{3534.123841f, -954.647784f}, {-0.33545201f, 0.94205730f}, 52, 0.920f, 10, 375, 3, .24f}, // Galerie de Montpensier
    {{3443.205211f, 1096.979170f}, {0.99915900f, 0.04100350f}, 36, 1.264f, 12, 378, 3, .24f}, // Face au Sénat
    {{3440.739715f, 1165.886026f}, {0.99915900f, 0.04100350f}, 34, 1.375f, 13, 381, 2, .24f}, // Au bord du Grand Bassin
    {{3429.328857f, 1108.628988f}, {-0.04100350f, 0.99915900f}, 44, 1.342f, 12, 383, 2, .24f}, // Chaises vertes
    {{3492.101267f, 1110.004033f}, {-0.04100350f, 0.99915900f}, 46, 1.177f, 14, 385, 2, .24f}, // Voiliers
    {{3436.060846f, 1056.747391f}, {-0.04100350f, 0.99915900f}, 31, 1.110f, 9, 387, 2, .24f}, // Parterre nord
    {{3485.222805f, 1179.039050f}, {-0.04100350f, 0.99915900f}, 32, 1.155f, 7, 389, 2, .24f}, // Parterre sud
    // Tour Montparnasse. Keep the central blue disc free for takeoff.
    {{2325.6822179f, 1660.3962404f}, {0.63792156f, -0.77010134f}, 22.53f, 0.511f, 7, 391, 2, .22f}, // Galerie nord
    {{2336.1745322f, 1669.3720377f}, {0.63792156f, -0.77010134f}, 22.02f, 0.654f, 6, 393, 2, .22f}, // Galerie sud
    {{2343.5401268f, 1641.8180949f}, {0.77010134f, 0.63792156f}, 10.653f, 0.831f, 4, 395, 2, .22f}, // Belvédère est
#include "champs_courses.inc"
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
    // Notre Dame 8 and 9. Centimetre profiles on the graded cathedral apron.
    {-160, 905, 906}, {1281, 893, 893}, {1749, 887, 887}, {2374, 878, 878}, {2998, 870, 870},
    {3563, 863, 863}, {3671, 861, 861}, {3947, 858, 858}, {4631, 849, 849}, {4859, 846, 846},
    {5316, 840, 840}, {5760, 834, 834},
    // Notre Dame 9
    {-125, 912, 914}, {176, 906, 908}, {308, 905, 905}, {921, 900, 900}, {1017, 899, 899},
    {1077, 898, 898}, {1209, 896, 896}, {2027, 886, 886}, {2207, 883, 883}, {2652, 877, 877},
    {3758, 863, 863}, {3890, 861, 861}, {4503, 853, 853}, {4587, 852, 852}, {5549, 839, 839},
    {5825, 836, 835},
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
    // Sacré-Cœur upper promenade. Slight east-west grade between the flights.
    {-115, 9683, 9683}, {108, 9682, 9682}, {493, 9681, 9681}, {899, 9679, 9679},
    {1218, 9678, 9678}, {1641, 9676, 9676}, {1985, 9675, 9675}, {2268, 9674, 9674},
    {2657, 9672, 9672}, {2988, 9671, 9671},
    // Both Invalides walks follow the continuous slope of the new court.
    {-125, 1088, 1089}, {379, 1088, 1089}, {2000, 1088, 1089}, {3525, 1088, 1089},
    {-125, 1077, 1078}, {224, 1077, 1078}, {1760, 1077, 1078}, {3725, 1077, 1078},
    // Garnier 21
    {-87, 898, 898}, {778, 898, 898}, {1139, 900, 904}, {1763, 902, 905},
    // Nelson-Mandela and the forecourt.
    {-134, 908, 908}, {1700, 908, 908}, {7734, 916, 916},
    {-140, 917, 917}, {2600, 921, 921}, {11540, 920, 920},
    {-117, 789, 789}, {6100, 789, 789}, {6317, 789, 789},
    {-104, 921, 921}, {4604, 921, 921},
    // Under the Canopée. The lower gallery has a separate contact surface.
    {-135, 909, 909}, {4235, 865, 865},
    {-127, 112, 112}, {3027, 112, 112},
    {-102, 920, 920}, {2602, 916, 916},
    // Beaubourg. Inner and outer edges of each circuit.
    {-119, 815, 837}, {400, 816, 842}, {2800, 817, 844}, {4400, 824, 851}, {5000, 825, 853}, {6600, 830, 860}, {7700, 832, 864}, {9619, 835, 868},
    {-115, 772, 771}, {500, 714, 714}, {1100, 666, 666}, {1700, 621, 621}, {2300, 594, 594}, {2800, 578, 578}, {3015, 574, 574},
    {-121, 778, 779}, {500, 715, 715}, {1100, 669, 669}, {1700, 625, 625}, {2300, 597, 597}, {2800, 580, 580}, {3321, 568, 568},
    {-121, 572, 577}, {1000, 573, 578}, {3200, 571, 577}, {4621, 572, 578},
    {-113, 748, 748}, {200, 714, 714}, {800, 667, 666}, {1400, 623, 623}, {2000, 596, 596}, {2500, 579, 579}, {3013, 566, 566},
    {-124, 952, 952}, {5024, 952, 952},
    {-123, 952, 952}, {1723, 952, 952},
    {-122, 952, 952}, {2222, 952, 952},
    {-122, 908, 905}, {1422, 908, 905},
    {-125, 767, 767}, {400, 718, 717}, {500, 709, 709}, {1200, 654, 654}, {1600, 626, 626}, {1700, 620, 620}, {2025, 605, 606},
    // The column base and the park walks have separate ground profiles.
    {-111, 846, 847}, {1611, 843, 844},
    {-117, 856, 857}, {1617, 853, 854},
    {-109, 849, 849}, {1309, 855, 856},
    {-112, 925, 925}, {340, 926, 926}, {862, 925, 924}, {1112, 927, 927},
    {-105, 936, 939}, {233, 945, 949}, {523, 949, 952}, {905, 950, 953},
    {-78, 1123, 1123}, {1178, 1123, 1123},
    {-78, 1123, 1123}, {1178, 1123, 1123},
    {-69, 532, 532}, {1769, 533, 533},
    {-69, 533, 533}, {1469, 533, 533},
    {-69, 533, 533}, {1669, 532, 532},
    {-69, 531, 531}, {1269, 531, 531},
    {-69, 530, 530}, {1569, 529, 529},
    {-69, 529, 529}, {1269, 529, 529},
    {-69, 530, 530}, {1369, 530, 530},
    {-69, 531, 531}, {1669, 532, 532},
    {-73, 624, 624}, {873, 624, 624},
    {-73, 625, 625}, {973, 626, 625},
    {-73, 625, 626}, {1073, 626, 626},
    {-73, 625, 625}, {973, 625, 624},
    {-73, 624, 624}, {647, 623, 623}, {873, 624, 623},
    {-73, 623, 623}, {1173, 624, 623},
    // Heights along the three new forecourts.
    {-117, 528, 521}, {1317, 563, 556},
    {-110, 585, 590}, {3010, 680, 685},
    {-104, 671, 665}, {1504, 710, 704},
    {-117, 1025, 1025}, {2017, 1003, 1003},
    {-128, 1026, 1026}, {2028, 1004, 1004},
    {-118, 1002, 999}, {2718, 1002, 1000},
    {-120, 1029, 1026}, {3320, 1029, 1027},
    {-119, 1033, 1030}, {3819, 1034, 1031},
    {-93, 1025, 1025}, {1993, 1004, 1004},
    {-129, 1015, 1012}, {3329, 1016, 1013},
    {-137, 1013, 1010}, {5037, 1014, 1012},
    {-97, 872, 872}, {1397, 874, 875},
    {-97, 876, 876}, {1697, 879, 879},
    {-97, 882, 881}, {1497, 883, 883}, // Bourse 3, return beside the Porte du Louvre steps
    {-97, 884, 883}, {1497, 885, 884},
    {-97, 885, 884}, {1397, 884, 883},
    {-97, 883, 883}, {1697, 880, 880},
    {-97, 879, 879}, {1397, 876, 876},
    {-97, 874, 875}, {1697, 872, 872},
    {-97, 871, 871}, {1597, 870, 870},
    {-97, 870, 871}, {1297, 871, 871},
    // Heights along the phase 5 paths.
    {-89, 775, 774}, {1189, 788, 786},
    {-79, 778, 776}, {1079, 789, 788},
    {-102, 773, 770}, {2002, 776, 774},
    {-105, 770, 768}, {1805, 773, 771},
    {-55, 707, 707}, {3555, 706, 706},
    {-52, 707, 707}, {3452, 706, 706},
    {-102, 706, 707}, {4602, 705, 705},
    {-102, 707, 707}, {4902, 706, 706},
    {-94, 715, 715}, {1794, 714, 715},
    {-102, 711, 712}, {1902, 711, 711},
    {-85, 714, 714}, {4885, 715, 716},
    {-92, 710, 711}, {1851, 711, 711}, {5292, 712, 713},
    {-126, 1787, 1788}, {426, 1786, 1787}, {3726, 1786, 1787},
    {-138, 1812, 1813}, {3538, 1811, 1812},
    {-134, 1793, 1793}, {4534, 1810, 1811},
    {-118, 1795, 1794}, {4718, 1814, 1813},
    {-111, 1786, 1786}, {3211, 1786, 1786},
    {-116, 1818, 1817}, {3316, 1818, 1817},
    // Montparnasse observation deck, above the technical level.
    {-52, 23459, 23459}, {2305, 23459, 23459},
    {-66, 23459, 23459}, {2268, 23459, 23459},
    {-84, 23459, 23459}, {1150, 23459, 23459},
#include "champs_grades.inc"
};
// clang-format on

inline Place position(const Course &c, Track path, const Knot *profile = ground) {
    const float along = path.along, co = path.lane / c.radius;
    F2 side(-c.axis.y, c.axis.x);
    F2 at = c.start + c.axis * along + side * path.lane;
    F2 facing = glm::normalize(c.axis * path.dx + side * path.dy);
    int first = c.first, end = c.first + c.count - 1;
    while (first + 1 < end && profile[first + 1].station < 100.f * along)
        ++first;
    auto a = profile[first], b = profile[first + 1];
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
inline constexpr float runStride = 1.33f, runStance = .386f;
inline F hipAt(float phase, Manner pose = {}) {
    if (pose.seated && pose.sit > 0.f) {
        float support = gesture::chair(pose.sit).x;
        return {
            .023f * pose.gaze + .061f * pose.lean + std::lerp(.026f, .013f, support) * pose.weight,
            std::lerp(.902f - .139f * pose.flinch, pose.bench ? .548f : .544f - .031f * pose.flinch, support),
            .032f * pose.gesture * support};
    }
    float offset = .018f * pose.sway * sinf(2.f * float(pi) * (phase + .14f));
    float bob = (.012f + .012f * pose.sway) * cosf(4.f * float(pi) * (phase - .27f));
    if (pose.running) {
        offset *= .68f;
        bob = -.043f * cosf(4.f * float(pi) * (phase - .5f * runStance));
    }
    return {pose.moving * offset + .023f * pose.gaze + .061f * pose.lean + .026f * pose.weight,
            .902f + pose.moving * bob - .139f * pose.flinch, 0};
}
inline bool hasUmbrella(unsigned seed, int weather, bool covered) {
    return weather == 1 && !covered && unit(seed + 5) < .59;
}
// Shared pose in unscaled local metres, including the raised umbrella arm.
struct Limbs {
    F socket, knee, ankle, shoulder, elbow, hand;
};
inline F kneeAt(F socket, F ankle, float length) {
    F axis = ankle - socket;
    float bend = sqrtf(max(.0009f, length * length - .25f * glm::dot(axis, axis)));
    return .5f * (ankle + socket) + glm::normalize(glm::cross(axis, F(1, 0, 0))) * bend;
}
inline Limbs standingLimbs(int i, F hip, float phase, float stride, F slope, bool umbrella,
                           const Manner &pose) {
    float sign = i ? 1.f : -1.f;
    float t = phase + i * .5f;
    t -= floorf(t);
    // The runner loses ground contact between push-off and the opposite
    // heel strike. Scale both stride and phase so the loaded foot stays put.
    float arc, advance, lift, lateral;
    if (pose.running) {
        float swing = clamp((t - runStance) / (1.f - runStance), 0.f, 1.f);
        arc = sinf(float(pi) * swing);
        advance = runStride * stride * (.5f * runStance - t + swing * swing * (3.f - 2.f * swing)) -
                  .119f * arc * arc;
        arc *= pose.moving;
        lift = .232f * arc * arc;
        lateral = sign * (.118f - .026f * pose.moving);
    } else if (pose.sideOffset != 0.f) {
        const auto foot = gesture::lateralFoot(sign, pose.sideOffset, pose.sideProgress);
        lateral = foot.x;
        advance = foot.z;
        lift = foot.y;
        arc = sqrtf(lift / .127f);
    } else {
        // The free foot follows the sampled rotations. During stance subtract
        // distance exactly, preserving the planted sole for every stride.
        auto swing = gesture::swing(t);
        advance = (pose.stairStride ? pose.stairStride : stride) * (.5f * gesture::stance - t + swing.x);
        lift = swing.y * pose.moving;
        if (pose.stairStride)
            lift *= 1.f + 1.6f * std::abs(slope.z);
        arc = sqrtf(lift / .127f);
        lateral = sign * (.118f + (swing.w - .026f) * pose.moving);
    }
    if (pose.sideOffset == 0.f) {
        float rest = pose.seated ? gesture::footRest(sign) : .047f * sign;
        advance = std::lerp(rest, advance, pose.moving);
    }
    F ankle(lateral, .087f + slope.x * lateral + slope.z * advance + lift, advance);
    float amplitude = pose.running ? pose.moving : gesture::stop(pose.moving).x;
    if (pose.sideOffset != 0.f)
        amplitude *= .32f; // Keep fingertips clear of the rim during a side step.
    float pendulum = -amplitude * pose.swing * cosf(2.f * float(pi) * (t - .05f - pose.armLag));
    float socketX = pose.sideOffset != 0.f ? .118f * sign : lateral;
    F socket = hip + F(socketX, .007f * pendulum, -.024f * pendulum);
    F knee;
    if (pose.sideOffset != 0.f) {
        // Almost straight at the start and end. Drive the small lateral
        // bend from the lift to avoid a snap at full leg extension.
        F bend = glm::normalize(glm::cross(ankle - socket, F(1, 0, 0)));
        knee = .5f * (socket + ankle) + (.030f + .118f * arc) * bend;
    } else
        knee = kneeAt(socket, ankle, .412f + .034f * arc);
    // The arm lags the opposite leg slightly. Keep segment lengths fixed
    // through the swing, including the transition into a resting stance.
    F shoulder =
        hip + F(sign * .195f, .489f + .012f * pendulum + .006f * pose.breath - sign * .009f * pose.weight,
                .045f + .047f * pendulum - .023f * sign * pose.gaze);
    if (pose.running) {
        // Drive the elbow back while the opposite foot advances. Rotate
        // both bones together, keeping a near-right angle at the elbow.
        float angle = -.31f + .68f * pendulum;
        float fore = angle + 1.67f;
        F elbow = shoulder + F(sign * .043f, -.287f * cosf(angle), .287f * sinf(angle));
        F hand = elbow + F(-sign * .052f, -.277f * cosf(fore), .277f * sinf(fore));
        return {socket, knee, ankle, shoulder, elbow, hand};
    }
    float upper = .114f * pendulum - .025f;
    float forearm = .102f * pendulum + .101f + .031f * (pose.swing - 1.f) +
                    pose.moving * (.042f * (pose.sway - 1.f) + .39f * sign * pose.armLag);
    F elbow = shoulder + F(sign * .06f, -sqrtf(.289f * .289f - upper * upper), upper);
    F hand = elbow + F(-sign * .017f, -sqrtf(.278f * .278f - forearm * forearm), forearm);
    float gesture = (umbrella ? -1 : pose.gestureSide) == int(sign) ? pose.gesture : 0.f;
    // The umbrella occupies the positive-side hand throughout the pass.
    float shield = std::max(0.f, sign * (umbrella ? -std::abs(pose.shield) : pose.shield));
    if (gesture > 0 || shield > 0) {
        // Keep both arm segments at their physical length when raising
        // a phone or gesturing to the person walking alongside.
        F target = hip + (pose.phone ? F(-.10f, .445f + .009f * pose.breath, .39f)
                                     : F(sign * (.285f + .057f * pose.emphasis),
                                         .36f + .10f * gesture + .046f * pose.emphasis, .465f));
        hand = glm::mix(hand, target, gesture);
        hand = glm::mix(hand, hip + F(sign * .14f, .72f, .30f), shield);
        F reach = hand - shoulder;
        F bendDir = glm::normalize(glm::cross(reach, F(-1, 0, 0)));
        F bent = .5f * (hand + shoulder) +
                 bendDir * sqrtf(max(0.f, .285f * .285f - .25f * glm::dot(reach, reach)));
        elbow = glm::mix(elbow, bent, float(sm(0., .35, gesture + shield)));
    }
    if (pose.leash && i) {
        elbow = shoulder + F(.064f, -.276f, -.042f);
        hand = elbow + F(.022f, -.137f, .238f + .023f * pose.emphasis);
    }
    if (pose.photo > 0.f) {
        F lens = headAt(hip, pose) + F(.084f * sign, -.031f, .208f);
        hand = glm::mix(hand, lens, pose.photo);
        F reach = hand - shoulder;
        F direction = glm::normalize(glm::cross(reach, F(-1, 0, 0)));
        F bent = (hand + shoulder) * .5f +
                 direction * sqrtf(max(0.f, .285f * .285f - .25f * glm::dot(reach, reach)));
        elbow = glm::mix(elbow, bent, float(sm(0., .35, pose.photo)));
    }
    if (umbrella && i) {
        elbow = hip + F(.278f, .231f, .115f);
        hand = hip + F(.185f, .391f, .276f);
    }
    return {socket, knee, ankle, shoulder, elbow, hand};
}
inline Limbs limbs(int i, F hip, float phase, float stride, F slope, bool umbrella, const Manner &pose) {
    if (!pose.seated || pose.sit <= 0.f)
        return standingLimbs(i, hip, phase, stride, slope, umbrella, pose);
    const float sign = i ? 1.f : -1.f;
    auto seat = gesture::chair(pose.sit);
    F socket = hip + F(.118f * sign, 0, 0);
    // The chair route backs the pelvis up by standOffset. Counter that
    // displacement in both ankles, without dragging the feet underneath.
    float depth = gesture::footRest(sign) + gesture::standOffset * float(sm(0., 1., pose.sit));
    F ankle(.118f * sign, .087f, depth);
    if (pose.bench)
        ankle = F(.145f * sign, .087f, .39f + .036f * sign);
    ankle.y += pose.floorOffset + slope.x * ankle.x + slope.z * ankle.z;
    F knee = pose.bench ? F(.142f * sign, .553f, .438f) : kneeAt(socket, ankle, .412f + .022f * seat.x);
    F shoulder =
        hip + F(sign * .195f, .489f + .006f * pose.breath, .045f + .022f * pose.gesture + .62f * seat.y);
    F hand = i ? cupAt(hip, pose).hand : pose.bench ? F(-.175f, .727f, .414f) : F(-.174f, .839f, .483f);
    if (!i)
        hand += pose.gesture * F(-.075f + .052f * pose.emphasis, .246f + .04f * pose.emphasis, -.087f);
    auto elbowAt = [&] {
        F axis = hand - shoulder;
        F bend = glm::normalize(glm::cross(axis, F(1, 0, 0)));
        if (!pose.bench) {
            // Rotate the bend around the shoulder-hand line to bring the
            // forearm over the table rim without lengthening either bone.
            float open = .76f * sign * seat.w;
            F side = glm::normalize(glm::cross(bend, axis));
            bend = sqrtf(1.f - open * open) * bend - open * side;
        }
        return .5f * (hand + shoulder) - bend * sqrtf(max(0.f, .08f - .25f * glm::dot(axis, axis)));
    };
    if (pose.sit < 1.f) {
        const auto start = standingLimbs(i, hip, phase, stride, slope, false, pose);
        shoulder = glm::mix(start.shoulder, shoulder, seat.w);
        hand = glm::mix(start.hand, hand, seat.w);
        hand.y += 1.1f * seat.y;
        return {socket, knee, ankle, shoulder, glm::mix(start.elbow, elbowAt(), float(sm(0., .3, seat.w))),
                hand};
    }
    return {socket, knee, ankle, shoulder, elbowAt(), hand};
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
            1.09 + .37 * unit(928 + k * 13), c.covered, [&](Track path) { return position(c, path); }, callback,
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
inline F2 response(F p, F forward, unsigned index, double t, const paris_walk::Aircraft &aircraft,
                   double speed = -1.) {
    if (!aircraft.airborne || glm::dot(aircraft.position - p, aircraft.position - p) > 34.f * 34.f)
        return {};
    if (speed<0.)
        speed = (distanceAt(index, t + step) - distanceAt(index, t)) / step;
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
