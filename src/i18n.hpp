#pragma once
#include <string_view>

namespace ik {
// Language is selected before creating either renderer. Simulation strings
// stay canonical for old black boxes and comparisons in the physics code.
inline bool english = false;
inline const char *tr(const char *fr, const char *en) {
    return english ? en : fr;
}

// Keep the keyboard shortcut visible even when a controller is connected.
inline const char *pauseSettingsKeys(bool pad, bool xbox) {
    if (!pad)
        return tr("B (clavier)", "B key");
    return xbox ? tr("B (clavier)  /  X", "B key  /  X")
                : tr("B (clavier)  /  Carré", "B key  /  Square");
}

inline const char *siteText(const char *fr) {
    if (!english || !fr)
        return fr;
    static constexpr struct {
        std::string_view name;
        const char *en;
    } sites[] = {{"PARC OUEST", "WEST PARK"},
                 {"TERRASSE EST", "EAST TERRACE"},
                 {"RIVE SUD", "SOUTH BANK"},
                 {"TOIT NORD", "NORTH ROOF"},
                 {"HORIZON EST", "EAST SKYLINE"},
                 {"PONTON SUD", "SOUTH PIER"},
                 {"PONTON NORD", "NORTH PIER"},
                 {"TOUR EIFFEL", "EIFFEL TOWER"},
                 {"ÎLE AUX CYGNES", "ISLE OF SWANS"},
                 {"PONTON", "PIER"},
                 {"TOIT", "ROOF"},
                 {"SOL", "GROUND"},
                 {"DALLE", "DECK"},
                 {"BASSIN", "POOL"}};
    for (auto entry : sites)
        if (fr == entry.name)
            return entry.en;
    return fr;
}
inline std::string_view causeText(std::string_view fr) {
    if (!english)
        return fr;
    static constexpr struct {
        std::string_view name, en;
    } causes[] = {{"Impact avec un passant", "Pedestrian collision"},
                  {"Impact avec un chien", "Dog collision"},
                  {"Impact avec le mobilier urbain", "Street furniture collision"},
                  {"Impact avec une devanture", "Shopfront collision"},
                  {"Impact avec un cycliste", "Cyclist collision"},
                  {"Impact avec un véhicule", "Vehicle collision"},
                  {"Impact avec une rame de métro", "Metro train collision"},
                  {"Impact avec un train", "Train collision"},
                  {"Impact avec une voiture garée", "Parked car collision"},
                  {"Impact avec un bateau", "Boat collision"},
                  {"Impact avec un voilier", "Sailboat collision"},
                  {"Impact avec un ferry", "Ferry collision"},
                  {"Impact avec une bouée", "Buoy collision"},
                  {"Impact avec un kayak", "Kayak collision"},
                  {"Chute dans un bassin", "Fell into a pool"},
                  {"Appui insuffisant", "Insufficient support"},
                  {"Impact urbain", "Urban collision"},
                  {"Atterrissage brutal", "Hard landing"},
                  {"Attitude instable", "Unstable attitude"},
                  {"Limite de la vallée", "Valley boundary"},
                  {"Limite du secteur de Paris", "Paris boundary"},
                  {"Limite du secteur de Perth", "Perth boundary"},
                  {"Station lacustre", "Lakeside station"},
                  {"Impact sur la plateforme", "Platform impact"},
                  {"Ponton", "Pier"},
                  {"Amerrissage", "Water landing"},
                  {"Relief", "Terrain"},
                  {"Sapin", "Fir tree"},
                  {"Contact avec un anneau", "Ring collision"},
                  {"Mât de balise", "Beacon pole"},
                  {"Posé dans la galerie", "Landed in the arcade"},
                  {"Sortie de la galerie", "Left the arcade"},
                  {"Sortie du parcours", "Left the course"},
                  {"Atterrissage avant l’arrivée", "Landed before the finish"},
                  {"Porte manquée", "Missed gate"}};
    for (auto entry : causes)
        if (fr == entry.name)
            return entry.en;
    return fr;
}
} // namespace ik
