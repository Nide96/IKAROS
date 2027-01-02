#include "gpu/renderer.hpp"
#include "rcn3/bridge.hpp"
#include "gpu/benchmark_surface.hpp"
#include "gpu/flight_stability.hpp"
#include "gpu/street_views.hpp"
#include "gpu/acro_benchmark.hpp"
#include "gpu/halles_benchmark.hpp"
#include "gpu/verrieres_benchmark.hpp"
#include "gpu/mission_benchmark.hpp"
#include "gpu/mystery_benchmark.hpp"
#include "gpu/profile_benchmark.hpp"
#include "gpu/endurance_benchmark.hpp"
#include "gpu/urban_inspection.hpp"
#include "gpu/facades_inspection.hpp"
#include "gpu/facades_058.hpp"
#include "gpu/facades_059.hpp"
#include "gpu/facades_060.hpp"
#include "gpu/facades_061.hpp"
#include "gpu/seine_pass.hpp"
#include "gpu/est_inspection.hpp"
#ifdef IKAROS_SEINE_FILM
#include "gpu/seine_film.hpp"
#endif
#include "gpu/film_cathedrale.hpp"
#include "gpu/startup_benchmark.hpp"
#include "gpu/launch_previews.hpp"
#include "gpu/iena_inspection.hpp"
#include "gpu/discovery.hpp"
#include "ponts_test.hpp"
#include "quartier.hpp"
#include "gpu/ponts_vk.hpp"
#include "gpu/survey_flight.hpp"
#include "gpu/freestyle.hpp"
#include "hardware.hpp"
#include "launch_settings.hpp"
#include "frame_limit.hpp"
#include "flight_stats.hpp"
#include "passport.hpp"
#include <charconv>
#include <numeric>
#include <iomanip>
#include <optional>
#include <memory>

namespace ik::gpu {
constexpr auto version = "0.73.0";
constexpr auto usage = R"(IKAROS 0.73.0 • SDL GPU / Vulkan
./jouer.sh --sdl-gpu [--paris [1..95] | --perth [1..6] | --lac [1..2] | --rivoli] [--demo] [--balanced | --extreme-110 | --extreme-125 | --extreme-150 | --medium | --noel | --eco] [--taa]
  --derniere-rame         suivre la ligne 2 de Barbès à La Chapelle en Sport
  --charonne              GPS, de Bastille vers le métro Charonne
  --charonne-100          les deux cours du 100, rue de Charonne
  --lappe                 rue de Lappe, côté Roquette
  --barbes                départ GPS face au viaduc de la ligne 2
  --barbes-poses          vérifier les trajectoires de la ligne 2 sur CPU
  --barbes-hors-ecran     survoler le viaduc et le nord du 18e hors écran
  --clignancourt           départ GPS boulevard Ornano, face à la porte de Clignancourt
  --plein-ecran            lancer le vol en plein écran
  --jules-joffrin          départ GPS face au métro et au manège, R pour revenir
  --pere-lachaise          départ en GPS face à la porte principale
  --gambetta               décoller face à la mairie du 20e, touche R pour recommencer
  --gare-de-lyon           départ du parvis face au hall 1, touche R pour recommencer
  --montorgueil            vol libre vers le Sentier
  --facades-poses          vérifier les 16 cadrages sur CPU, sans affichage
  --facades-avant          huit façades de référence en plein écran, Extrême 110 %
  --facades-apres          mêmes cadrages avec les ressources révisées
  --seine-hors-ecran       survols et trois chronos sans fenêtre, avec relevés mémoire
  --onze-poses             vérifier les trajectoires du 11e sur CPU
  --douze-poses            vérifier les trajectoires du 12e sur CPU
  --vingt-poses            vérifier les trajectoires du 20e sur CPU
  --nord-poses            vérifier les trajectoires du 18e sur CPU
  --ornano-poses            vérifier les trajectoires du nord du 18e sur CPU
  --onze-hors-ecran        survoler le 11e hors écran
  --douze-hors-ecran       survoler le 12e hors écran
  --vingt-hors-ecran       survoler le 20e hors écran
  --nord-hors-ecran       survoler le 18e hors écran
  --ornano-hors-ecran       survoler le nord du 18e hors écran
  --halles-poses           vérifier les accès du 12e sur CPU
  --halles-hors-ecran      gare de Lyon et Aligre hors écran
  --est-poses              vérifier les positions de Paris Est sur CPU
  --est-hors-ecran         survoler Paris Est sans fenêtre, vues et temps par image
  --seine-poses            vérifier les survols des quais sur CPU
  --seine-{avant,apres}    vues de jour et du soir, chronos et mémoire en plein écran
  --film-cathedrale        filmer les 12 portes en FPV à 60 i/s sur 780M, avec FFmpeg
  --paris061-poses         contrôler les 24 cadrages et les 12 vols sur CPU
  --paris061-avant         10 000 façades, photos et vols sans limiteur, Extrême 110 %
  --paris061-apres         mêmes plans et vols en plein écran avec toutes les façades éligibles
  --paris060-poses         contrôler les 24 cadrages et les 12 vols sur CPU
  --paris060-avant         5 000 façades, photos et vols sans limiteur, Extrême 110 %
  --paris060-apres         mêmes plans et vols en plein écran avec 10 000 façades
  --paris059-poses         contrôler les 24 cadrages et les 12 vols sur CPU
  --paris059-avant         500 façades, photos et vols sans limiteur, Extrême 110 %
  --paris059-apres         mêmes plans et vols en plein écran avec 5 000 façades
  --paris058-poses         vérifier les 24 cadrages et les travellings sur CPU
  --paris058-avant         douze façades témoins en plein écran, Extrême 110 %
  --paris058-apres         mêmes plans avec les aménagements de Paris 0.58
  --rue-montmartre         vol libre vers les Grands Boulevards
  --grand-cerf             vol libre depuis Dussoubs vers le passage du Grand-Cerf
  --bourg-abbe             vol libre depuis Palestro vers le passage du Bourg-l’Abbé
  --panoramas / --verdeau  passages couverts depuis Saint-Marc ou le Faubourg-Montmartre
  --saint-eustache         escalier de Turbigo et départ de la rue Montmartre
  --porte-louvre           jardin des Halles, face à la descente près de la Bourse
  --rivoli                 démo de 30 s en boucle, Entrée pour piloter au départ 17
  --demo                   tour automatique, Entrée pour décoller soi-même
  --visite-quartier        Saint-Eustache → Beaubourg, Espace pause, R reprise au départ, Échap sortie
  --freestyle [--record]   vol FPV Paris → Perth, plein écran 780M, Échap pour quitter
  --balanced               Équilibré, définition adaptative sans limiteur, ciel dégagé et TAA
  --extreme-110            Extrême 110 %, éclairage cinématique sans limiteur
  --extreme-125            Extrême 125 %, mêmes effets avec plus de pixels
  --extreme-150            Extrême 150 % (--extreme), mêmes effets avec plus de pixels
  --medium                 ancien profil Moyen limité à 60 i/s pour les comparaisons historiques
  --noel                   heure bleue, neige à Paris et au lac, été à Perth, profil Moyen
  --eco                    désactiver le MSAA
  --taa                    filtre temporel (T pour basculer en vol)
  --benchmark-acro-{alpine,perth,paris} --medium | --taa    essai FPV des phases 4 et 5
  --endurance-{rivoli,seine,montmartre,perth,lac}  120 s de pilotage Acro à 480 Hz, Extrême 110 %
  --inspection-{rivoli,seine,montmartre,perth,lac}  contrôle visuel hors écran, sans mesure de performance
  --demarrage-{rivoli,perth,lac} --froid | --chaud  première image hors écran, cache isolé par le relais
  --benchmark-halles       80 s en Acro, jardin, patio et Saint-Eustache, profil Moyen
  --visite-cite            Sainte-Chapelle, Bourse et République en FPV, plein écran, 255 s
  --benchmark-cite         même vol chronométré, option --offscreen pour le rendu seul
  --visite-63              vol FPV des 63 lieux et de Nation, Espace pause, H légendes, Échap quitter
  --visite-rivedroite      du pont Neuf à Morland via la place des Vosges, FPV, 5 min 26
  --benchmark-rivedroite   même vol chronométré, option --offscreen pour le rendu seul
  --visite-marais          de République à la place des Vosges en FPV, plein écran, 4 min
  --benchmark-marais       même vol chronométré, option --offscreen pour le rendu seul
  --visite-vivienne      Vivienne et Colbert aller-retour, FPV Extrême 110 %, 166 s
  --visite-boulevards      Panoramas, Jouffroy et Verdeau aller-retour, FPV Extrême 110 %, 192 s
  --navigation-paris       Vol libre guidé sur la trace du Sentier, sans capture
    --manette              Test guidé après la mesure
  --sentier-sport          Les Secrets du Sentier, Sport FPV, Extrême 110 % plein écran
  --ventre-sport           Le Ventre de Paris, Sport FPV, Extrême 110 % plein écran
  --verrieres-sport        Les Trois Verrières, Sport FPV, Extrême 110 % plein écran
    --film-verrieres       Enregistrer aussi le tour, HUD compris, à 60 i/s
  --chrono-gares           cinq passages FPV de 18 s, plein écran Extrême 110 %
  --balanced               aussi après --chrono-gares ou --chrono-boulevards pour tester Équilibré
  --chrono-vivienne / --chrono-boulevards   même vol chronométré en plein écran
  --visite-passages        Grand-Cerf et Bourg-l’Abbé aller-retour en FPV, Extrême 110 %, 96 s
  --chrono-passages        même vol chronométré en plein écran
  --visite-canal           du quai de Jemmapes à Louis Blanc, FPV Extrême 110 %, 2 min
  --benchmark-canal        même vol chronométré, option --offscreen pour le rendu seul
  --visite-chatelet        des Halles au pont au Change en FPV, plein écran, 2 min
  --benchmark-chatelet     même vol chronométré, option --offscreen pour le rendu seul
  --visite-monuments       grand tour de Paris, du Luxembourg à République, plein écran, 11 min 30
  --benchmark-monuments    même vol chronométré, option --offscreen pour le rendu seul
  --visite-rives           du Luxembourg au Palais-Royal en FPV, plein écran, 295 s
  --benchmark-rives        même vol chronométré, option --offscreen pour le rendu seul
  --visite-coeur           Paris, des Halles aux Tuileries en FPV, plein écran, 230 s
  --benchmark-coeur        même vol chronométré, option --offscreen pour le rendu seul
  --visite-pompidou        visite plein écran, clavier libre sur le second écran, sans mesure
  --benchmark-pompidou     90 s en Acro, Piazza, Forum, toit et Stravinsky, profil Moyen
  --offscreen              après un benchmark Acro ou de quartier, sans présentation
  --benchmark-rivoli       mesure sur Radeon 780M sous Wayland
  --benchmark-paris        mesure sur la Seine, même configuration
  --benchmark-profils-{paris,perth,alpine} [--extremes | --extremes-110]
                           Équilibré / 150 %, 125 / 150 % ou 110 / 125 %
  --benchmark-perth --medium     Elizabeth Quay et Swan River
  --benchmark-alpine --medium    lac alpin et parcours
G  guide d’Iéna    F4  défi / vol libre
Relecture FPV   Haut  dernière seconde   Gauche / Droite  pas de 0,25 s   Bas  pause ou reprise   Espace  passer ou revoir
F  modes   B  Sport   N  départ   R  repartir   L  lumière
C  caméra (poursuite / FPV / cinéma)   V  vue verticale / retour
F5  météo   F6  illuminations de Noël (Moyen et Standard)
Maj + M  musique (L1 + R3 / LB + RS)   Maj + N  piste suivante (L1 + L3 / LB + LS)
P  pause   H  HUD   M  carte si disponible, sinon muet   F9  FPS   F11  plein écran   F12  capture   Échap  quitter
)";
constexpr auto englishUsage = R"(IKAROS 0.73.0 • SDL GPU / Vulkan
./jouer.sh --sdl-gpu [--paris [1..95] | --perth [1..6] | --lac [1..2] | --rivoli] [--demo] [--balanced | --extreme-110 | --extreme-125 | --extreme-150 | --medium | --noel | --eco] [--taa]
  --derniere-rame         track metro line 2 from Barbès to La Chapelle in Sport
  --charonne              GPS, from Bastille towards Charonne station
  --charonne-100          courtyards at 100 rue de Charonne
  --lappe                 Rue de Lappe from Rue de la Roquette
  --barbes                GPS takeoff facing the metro viaduct
  --barbes-poses          check line 2 poses on CPU
  --barbes-hors-ecran     fly along the viaduct and the north of Paris offscreen
  --clignancourt           start on boulevard Ornano facing Porte de Clignancourt
  --fullscreen             start the flight in fullscreen
  --jules-joffrin          GPS start facing the metro and carousel, R to reset
  --pere-lachaise          start in GPS facing the main gate
  --gambetta               start at Place Gambetta, press R to restart
  --gare-de-lyon           start on the forecourt facing Hall 1, press R to restart
  --montorgueil            free flight towards Sentier
  --facades-poses          check all 16 camera positions on CPU, without a display
  --facades-avant          eight baseline facades in fullscreen, Extreme 110%
  --facades-apres          same cameras with revised resources
  --seine-hors-ecran       flyovers and three timed laps without a window, with memory samples
  --onze-poses             check 11th district poses on CPU
  --douze-poses            check 12th district poses on CPU
  --vingt-poses            check 20th district poses on CPU
  --nord-poses            check 18th district poses on CPU
  --ornano-poses            check northern 18th district poses on CPU
  --onze-hors-ecran        fly the 11th district offscreen
  --douze-hors-ecran       fly the 12th district offscreen
  --vingt-hors-ecran       fly the 20th district offscreen
  --nord-hors-ecran       fly the 18th district offscreen
  --ornano-hors-ecran       fly the northern 18th district offscreen
  --halles-poses           check station and market access on CPU
  --halles-hors-ecran      fly through the station and market offscreen
  --est-poses              check eastern Paris camera paths on the CPU
  --est-hors-ecran         fly over eastern Paris offscreen, frames and timings
  --seine-poses            check riverside camera paths on the CPU
  --seine-{avant,apres}    day and dusk views, full-screen flights and memory
  --film-cathedrale        record all 12 gates in FPV at 60 fps on 780M with FFmpeg
  --paris061-poses         check the 24 views and 12 CPU flight paths
  --paris061-avant         10,000 fronts, screenshots and uncapped flights, Extreme 110%
  --paris061-apres         repeat the same fullscreen shots and flights with all eligible fronts
  --paris060-poses         check the 24 views and 12 CPU flight paths
  --paris060-avant         5,000 fronts, screenshots and uncapped flights, Extreme 110%
  --paris060-apres         repeat the same fullscreen shots and flights with 10,000 fronts
  --paris059-poses         check the 24 views and 12 CPU flight paths
  --paris059-avant         500 fronts, screenshots and uncapped flights, Extreme 110%
  --paris059-apres         repeat the same fullscreen shots and flights with 5,000 fronts
  --paris058-poses         check the 24 views and their camera paths on CPU
  --paris058-avant         twelve baseline facades in fullscreen, Extreme 110%
  --paris058-apres         repeat with the Paris 0.58 improvements
  --rue-montmartre         free flight towards the Grands Boulevards
  --grand-cerf             free flight from Dussoubs towards Passage du Grand-Cerf
  --bourg-abbe             free flight from Palestro towards Passage du Bourg-l’Abbé
  --panoramas / --verdeau  arcades from Rue Saint-Marc or Rue du Faubourg-Montmartre
  --saint-eustache         Turbigo steps and the start of Rue Montmartre
  --porte-louvre           Halles garden, facing the steps near the Bourse
  --rivoli                 30 s demo loop, press Enter to fly from site 17
  --demo                   automatic tour, press Enter to fly manually
  --balanced               Balanced, uncapped adaptive resolution, clear skies, temporal AA
  --extreme-110            Extreme 110%, uncapped scene with cinematic lighting
  --extreme-125            Extreme 125%, same effects with more pixels
  --extreme-150            Extreme 150% (--extreme), same effects with more pixels
  --medium                 legacy Medium with a 60 FPS cap for historical benchmarks
  --noel                   blue hour, snow in Paris and at the lake, summer in Perth, Medium
  --eco                    disable MSAA
  --taa                    temporal AA (press T to toggle during flight)
  --benchmark-acro-{alpine,perth,paris} --medium | --taa    phase 4 and 5 FPV test
  --endurance-{rivoli,seine,montmartre,perth,lac}  120 s of Acro flight at 480 Hz, Extreme 110%
  --inspection-{rivoli,seine,montmartre,perth,lac}  offscreen visual review without performance timing
  --demarrage-{rivoli,perth,lac} --froid | --chaud  offscreen first frame, cache isolated by the relay
  --visite-quartier        Saint-Eustache → Beaubourg, Space pause, R restart, Esc exit
  --freestyle [--record]   fullscreen 780M FPV flight from Paris to Perth, Esc to exit
  --benchmark-halles       80 s Acro flight over the garden, patio and church, Medium
  --visite-cite            Sainte-Chapelle, Bourse and République in FPV, fullscreen, 255 s
  --benchmark-cite         timed tour, add --offscreen for a render to texture
  --visite-63              63 Paris landmarks plus Nation, Space pause, H captions, Esc exit
  --visite-rivedroite      Pont Neuf to Morland via Place des Vosges, fullscreen FPV, 5 min 26
  --benchmark-rivedroite   timed flight, add --offscreen for a render to texture
  --visite-marais          République to Place des Vosges, fullscreen FPV, 4 min
  --benchmark-marais       timed flight, add --offscreen for a render to texture
  --visite-vivienne      Vivienne and Colbert FPV round trip, Extreme 110%, 166 s
  --visite-boulevards      Panoramas, Jouffroy and Verdeau FPV round trip, Extreme 110%, 192 s
  --navigation-paris       Free flight HUD along the Sentier trace, no snapshots
    --manette              Guided controller check after timing
  --sentier-sport          Secrets of the Sentier, Sport FPV, fullscreen Extreme 110%
  --ventre-sport           The Belly of Paris, Sport FPV, fullscreen Extreme 110%
  --verrieres-sport        Three Glass Roofs, Sport FPV, fullscreen Extreme 110%
    --film-verrieres       Also record the lap with the HUD at 60 fps
  --chrono-gares           five 18 s station flybys, fullscreen Extreme 110%
  --balanced               also after --chrono-gares or --chrono-boulevards for an uncapped adaptive run
  --chrono-vivienne / --chrono-boulevards   same timed flight in fullscreen
  --visite-passages        Grand-Cerf and Bourg-l’Abbé FPV round trip, Extreme 110%, 96 s
  --chrono-passages        same timed flight in fullscreen
  --visite-canal           Quai de Jemmapes to Louis Blanc, Extreme 110%, 2 min
  --benchmark-canal        timed flight, add --offscreen for a render to texture
  --visite-chatelet        Les Halles to Pont au Change, fullscreen FPV, 2 min
  --benchmark-chatelet     timed flight, add --offscreen for a render to texture
  --visite-monuments       Paris grand tour from Luxembourg to République, fullscreen, 11 min 30
  --benchmark-monuments    timed tour, add --offscreen for a render to texture
  --visite-rives           Luxembourg to Palais-Royal in FPV, fullscreen, 295 s
  --benchmark-rives        timed tour, add --offscreen for a render to texture
  --visite-coeur           Paris, Les Halles to the Tuileries in FPV, fullscreen, 230 s
  --benchmark-coeur        timed tour, add --offscreen for a render to texture
  --visite-pompidou        fullscreen tour, keyboard focus optional, no timing
  --benchmark-pompidou     90 s Acro flight over Beaubourg and Stravinsky, Medium
  --offscreen              after an Acro or district benchmark, no presentation
  --benchmark-rivoli       Radeon 780M benchmark under Wayland
  --benchmark-paris        Seine benchmark with the same settings
  --benchmark-profils-{paris,perth,alpine} [--extremes | --extremes-110]
                           Balanced / 150%, 125 / 150% or 110 / 125%
  --benchmark-perth --medium     Elizabeth Quay and the Swan River
  --benchmark-alpine --medium    alpine lake and course
G  Iéna guide    F4  trial / free flight
FPV replay   Up  last second   Left / Right  step by 0.25 s   Down  pause or resume   Space  skip or replay
F  modes   B  Sport   N  site   R  restart   L  lighting
C  camera (chase / FPV / cinema)   V  top-down / return
F5  weather   F6  Christmas lights (Medium and Standard)
Shift + M  music (L1 + R3 / LB + RS)   Shift + N  next track (L1 + L3 / LB + LS)
P  pause   H  HUD   M  map if available, otherwise mute   F9  FPS   F11  fullscreen   F12  screenshot   Esc  exit
)";
struct Options {
    bool visitQuarter = false;
    bool medium = false, taa = false, paris = true, rivoli = false, demo = false, bench = false, eco = false;
    bool noel = false, alpine = false, acroBench = false, offscreen = false;
    bool freestyle = false, record = false, districtBench = false, districtTour = false;
    bool blueTest = false, trainTest = false, streetTest = false, mysteryTest = false, qualify = false;
    bool padCheck = false, discoveryTest = false, bridgeTest = false;
    bool navigationParis = false, verrieresSport = false, verrieresFilm = false, hallesSport = false, sentierSport = false;
    bool gares = false, galeries = false, boulevards = false, vivienne = false;
    bool canal = false, rivedroite = false, marais = false, chatelet = false, monuments = false, surveyTour = false, profiles = false;
    bool estTest = false;
    int districtTest = 0;
    bool lyonForecourt = false, gambetta = false, lachaise = false, joffrin = false;
    int charonne = 0;
    bool lastTrain = false, barbes = false, clignancourt = false, fullWindow = false;
    bool urbanTest = false, groundTest = false, railTest = false, seineTest = false, cathedralMovie = false;
    bool facades = false, facadesAfter = false, paris058 = false, paris059 = false, paris060 = false, paris061 = false;
    const ik::endurance::Route *longFlight = nullptr;
    bool makePreviews = false, districtsOnly = false;
    bool startupTest = false, warmCache = false;
    ik::gpu::profiles::Pair comparison = ik::gpu::profiles::balanced150;
    int cinemaScale = 0;
    bool balanced = false;
    Budget::Profile quality() const {
        if (cinemaScale == 110 || cinemaScale == 125 || cinemaScale == 150)
            return static_cast<Budget::Profile>(cinemaScale);
        return balanced || profiles || !medium ? Budget::Balanced : Budget::LegacyMedium;
    }
    int site = 0;
    std::optional<LaunchSettings> configured;
    // Keep the original fixed benchmark comparable. A normal Standard
    // flight gets the same living world as Medium, without its 60 Hz cap.
    bool dynamicWorld() const {
        return configured ? configured->dynamicWorld() : acroBench || medium || (!bench && !eco);
    }
    Options(int argc, char **argv) {
        groundTest = argc == 2 && std::string_view(argv[1]) == "--sols-paris";
        railTest = argc == 2 && std::string_view(argv[1]) == "--rails-paris";
        urbanTest = groundTest || railTest || (argc == 2 && std::string_view(argv[1]) == "--urbain-paris");
        const std::string_view routeName = urbanTest ? "--inspection-seine" : argc >= 2 ? argv[1] : "";
        paris058 = argc == 2 && (routeName == "--paris058-avant" || routeName == "--paris058-apres");
        paris059 = argc == 2 && (routeName == "--paris059-avant" || routeName == "--paris059-apres");
        paris060 = argc == 2 && (routeName == "--paris060-avant" || routeName == "--paris060-apres");
        paris061 = argc == 2 && (routeName == "--paris061-avant" || routeName == "--paris061-apres");
        if (argc == 2 && routeName == "--onze-hors-ecran") districtTest = 11;
        if (argc == 2 && routeName == "--douze-hors-ecran") districtTest = 12;
        if (argc == 2 && routeName == "--vingt-hors-ecran") districtTest = 20;
        if (argc == 2 && routeName == "--nord-hors-ecran") districtTest = 18;
        if (argc == 2 && routeName == "--barbes-hors-ecran") districtTest = 218;
        if (argc == 2 && routeName == "--ornano-hors-ecran") districtTest = 118;
        if (argc == 2 && routeName == "--halles-hors-ecran") districtTest = est_inspection::insideTwelfth;
        estTest = districtTest || (argc == 2 && routeName == "--est-hors-ecran");
        const bool seineOffscreen = argc == 2 && routeName == "--seine-hors-ecran";
        seineTest = seineOffscreen || (argc == 2 && (routeName == "--seine-avant" || routeName == "--seine-apres"));
        cathedralMovie = argc == 2 && routeName == "--film-cathedrale";
        if (estTest || seineTest || cathedralMovie || paris061 || paris060 || paris059 || paris058 ||
            (argc == 2 && (routeName == "--facades-avant" || routeName == "--facades-apres"))) {
            facades = bench = medium = taa = true;
            offscreen = estTest || seineOffscreen;
            facadesAfter = seineOffscreen || routeName.ends_with("-apres");
            cinemaScale = 110;
            return;
        }
        if ((routeName == "--decouverte-test" || routeName == "--ponts-test") && argc == 2) {
            bridgeTest = routeName == "--ponts-test";
            if (bridgeTest)
                ponts::isolated();
            else
                study::requireRehearsal();
            discoveryTest = bench = medium = balanced = taa = true;
            configured = LaunchSettings::load();
            if (bridgeTest && std::getenv("IKAROS_PARIS_VISUEL")) {
                if (configured->engine != LaunchSettings::vulkan || configured->cinemaScale()!=110)
                    throw std::runtime_error("Extrême 110 % requis");
                balanced = false;
                cinemaScale = 110;
            }
            if ((!cinemaScale && !configured->balanced()) || configured->map || configured->site || configured->activity ||
                configured->mode || !configured->fullscreen || !configured->taa || configured->maxFps)
                throw std::runtime_error("Plan de vol du lanceur différent de la découverte");
            return;
        }
        if (routeName == "--paris-mystere-test" &&
            (argc == 2 || (argc == 3 && std::string_view(argv[2]) == "--qualification"))) {
            qualify = argc == 3;
            mysteryTest = bench = medium = taa = true;
            cinemaScale = 110;
            site = 0;
            return;
        }
        if (argc == 2 && routeName == "--ma-rue-test") {
            streetTest = bench = medium = taa = true;
            cinemaScale = 110;
            site = 0;
            return;
        }
        if (argc == 2 && routeName == "--saint-lazare-test") {
            trainTest = bench = medium = taa = true;
            cinemaScale = 110;
            site = train::site;
            return;
        }
        if (argc == 2 && routeName == "--heure-bleue-test") {
            blueTest = bench = medium = taa = true;
            cinemaScale = 110;
            site = 1;
            return;
        }
        navigationParis = routeName == "--navigation-paris";
        sentierSport = navigationParis || routeName == "--sentier-sport";
        hallesSport = routeName == "--ventre-sport";
        if (routeName == "--verrieres-sport" || hallesSport || sentierSport) {
            verrieresFilm = !hallesSport && !sentierSport && argc == 3 && std::string_view(argv[2]) == "--film-verrieres";
            padCheck = navigationParis && argc == 3 && std::string_view(argv[2]) == "--manette";
            if (argc != 2 && !verrieresFilm && !padCheck)
                throw std::invalid_argument(usage);
            verrieresSport = bench = medium = taa = true;
            cinemaScale = 110;
            site = sentierSport ? passage_site::grandCerf : hallesSport ? 57 : passage_site::panoramas;
            return;
        }
        if (argc == 2 && (routeName == "--apercus-paris" || routeName == "--apercus-perth" ||
                          routeName == "--apercus-lac" || routeName == "--quartiers-paris")) {
            districtsOnly = routeName == "--quartiers-paris";
            paris = districtsOnly || routeName == "--apercus-paris";
            alpine = routeName == "--apercus-lac";
            makePreviews = bench = offscreen = medium = taa = true;
            cinemaScale = 110;
            return;
        }
        startupTest = argc == 3 && routeName.starts_with("--demarrage-");
        if (startupTest || (argc == 2 && (routeName.starts_with("--endurance-") ||
                                          routeName.starts_with("--inspection-")))) {
            offscreen = startupTest || routeName.starts_with("--inspection-");
            auto chosen = routeName.substr(routeName.find('-', 2) + 1);
            if (startupTest) {
                warmCache = std::string_view(argv[2]) == "--chaud";
                if ((!warmCache && std::string_view(argv[2]) != "--froid") ||
                    (chosen != "rivoli" && chosen != "perth" && chosen != "lac"))
                    throw std::invalid_argument(usage);
            }
            for (const auto &r : ik::endurance::routes)
                if (chosen == r.name) {
                    longFlight = &r;
                    paris = r.paris();
                    alpine = r.site == ik::endurance::Chalet;
                    rivoli = r.site == ik::endurance::RivoliStreet;
                    site = r.pad;
                    if (startupTest) {
                        auto &s = configured.emplace();
                        s.renderer = s.engine = LaunchSettings::vulkan;
                        s.vkQuality = LaunchSettings::Extreme110;
                        s.map = alpine ? 2 : paris ? 0 : 1;
                        s.mode = ACRO;
                        s.camera = 1;
                        s.site = site;
                        s.light = r.light;
                        s.weather = r.weather;
                        s.fps = s.maxFps = 0;
                        s.muted = s.music = 1;
                        s.normalize();
                    }
                    bench = medium = taa = true;
                    cinemaScale = 110;
                    return;
                }
            throw std::invalid_argument(usage);
        }
        if (routeName.starts_with("--benchmark-profils-")) {
            paris = routeName == "--benchmark-profils-paris";
            alpine = routeName == "--benchmark-profils-alpine";
            if (argc == 3 && std::string_view(argv[2]) == "--extremes-110")
                comparison = ik::gpu::profiles::extreme110_125;
            else if (argc == 3 && std::string_view(argv[2]) == "--extremes")
                comparison = ik::gpu::profiles::extreme125_150;
            else if (argc != 2)
                throw std::invalid_argument(usage);
            if (!alpine && !paris && routeName != "--benchmark-profils-perth")
                throw std::invalid_argument(usage);
            profiles = bench = medium = taa = true;
            return;
        }
        surveyTour = routeName == "--visite-63";
        districtTour = surveyTour || routeName == "--visite-vivienne" || routeName == "--visite-boulevards" || routeName == "--visite-passages" || routeName == "--visite-canal" || routeName == "--visite-rivedroite" ||
                       routeName == "--visite-marais" || routeName == "--visite-chatelet" || routeName == "--visite-pompidou" || routeName == "--visite-coeur" ||
                       routeName == "--visite-cite" || routeName == "--visite-rives" ||
                       routeName == "--visite-monuments";
        gares = routeName == "--chrono-gares";
        vivienne = routeName == "--visite-vivienne" || routeName == "--chrono-vivienne";
        boulevards = routeName == "--visite-boulevards" || routeName == "--chrono-boulevards";
        galeries = routeName == "--visite-passages" || routeName == "--chrono-passages";
        canal = routeName == "--visite-canal" || routeName == "--benchmark-canal";
        rivedroite = routeName == "--visite-rivedroite" || routeName == "--benchmark-rivedroite";
        marais = routeName == "--visite-marais" || routeName == "--benchmark-marais";
        chatelet = routeName == "--visite-chatelet" || routeName == "--benchmark-chatelet";
        monuments = routeName == "--benchmark-monuments" || routeName == "--visite-monuments";
        const bool rives = routeName == "--benchmark-rives" || routeName == "--visite-rives";
        const bool coeur = routeName == "--benchmark-coeur" || routeName == "--visite-coeur";
        const bool cite = routeName == "--benchmark-cite" || routeName == "--visite-cite";
        const bool pompidou = routeName == "--benchmark-pompidou" || routeName == "--visite-pompidou";
        if (surveyTour || gares || vivienne || boulevards || galeries || canal || rivedroite || marais || chatelet || pompidou || rives || cite || coeur || monuments ||
            routeName == "--benchmark-halles") {
            balanced = argc == 3 && !districtTour && (gares || boulevards) &&
                       std::string_view(argv[2]) == "--balanced";
            if (!balanced && argc != 2 && (districtTour || gares || vivienne || boulevards ||
                                           galeries || argc != 3 || std::string_view(argv[2]) != "--offscreen"))
                throw std::invalid_argument(usage);
            districtBench = bench = medium = taa = true;
            if (!balanced && (gares || canal || galeries || boulevards || vivienne))
                cinemaScale = 110;
            offscreen = !balanced && argc == 3;
            site = surveyTour  ? int(survey::Route::site)
                   : gares ? int(gares_course::Course::site)
                   : vivienne ? int(vivienne_course::Course::site)
                   : boulevards ? int(boulevards_course::Course::site)
                   : galeries   ? int(galeries_course::Course::site)
                   : canal      ? int(canal_course::Course::site)
                   : rivedroite ? int(rivedroite_course::Course::site)
                   : marais    ? int(marais_course::Course::site)
                   : chatelet  ? int(chatelet_course::Course::site)
                   : monuments ? int(monuments_course::site)
                   : rives     ? int(rives_course::site)
                   : cite      ? int(cite_course::site)
                   : coeur     ? int(coeur_course::site)
                   : pompidou  ? int(pompidou_course::site)
                               : int(halles_course::site);
            return;
        }
        if ((argc == 2 || argc == 3) && std::string_view(argv[1]) == "--freestyle") {
            if (argc == 3 && std::string_view(argv[2]) != "--record")
                throw std::invalid_argument(usage);
            record = argc == 3;
            freestyle = bench = medium = taa = true;
            return;
        }
        visitQuarter = argc == 2 && routeName == "--visite-quartier";
        if (visitQuarter || ((argc == 2 || argc == 3) && routeName == "--configured")) {
            auto settings = LaunchSettings::load();
            if (argc == 3) {
                settings.engine = LaunchSettings::vulkan;
                settings = settings.firstFlight(LaunchSettings::parseIntro(argv[2]));
            }
            if (visitQuarter) {
                LaunchSettings tour;
                tour.renderer = tour.engine = LaunchSettings::vulkan;
                tour.vkQuality = LaunchSettings::Extreme110;
                tour.fullscreen = 1;
                tour.hud = tour.christmas = tour.dynamicScale = 0;
                tour.muted = settings.muted;
                tour.volume = settings.volume;
                tour.language = settings.language;
                tour.maxFps = settings.maxFps;
                settings = tour;
            }
            const auto &s = configured.emplace(settings.forFlight());
            english = s.language == 1;
            if (!s.engine)
                throw std::runtime_error(tr("Configuration Vulkan invalide", "Invalid Vulkan configuration"));
            paris = s.map == 0;
            alpine = s.map == 2;
            rivoli = paris && s.activity == 2;
            demo = s.activity == 1 || rivoli;
            site = s.departure();
            balanced = s.balanced();
            cinemaScale = s.cinemaScale();
            medium = balanced || cinemaScale;
            eco = s.vkQuality == 0;
            taa = s.taa;
            return;
        }
        if ((argc == 3 || argc == 4) && std::string_view(argv[1]).starts_with("--benchmark-acro-")) {
            if (argc == 4 && std::string_view(argv[3]) != "--offscreen")
                throw std::invalid_argument(usage);
            offscreen = argc == 4;
            const std::string_view route(argv[1]), profile(argv[2]);
            alpine = route == "--benchmark-acro-alpine";
            paris = route == "--benchmark-acro-paris";
            medium = profile == "--medium";
            if ((!alpine && !paris && route != "--benchmark-acro-perth") || (!medium && profile != "--taa"))
                throw std::invalid_argument(usage);
            acroBench = bench = taa = true;
            return;
        }
        bool chosen = false;
        for (int i = 1; i < argc; ++i) {
            std::string_view a(argv[i]);
            if (a == "--plein-ecran" || a == "--fullscreen") {
                fullWindow = true;
                continue;
            }
            if (a == "--demo") {
                demo = true;
                continue;
            }
            const bool extreme = a == "--cinematic" || a == "--extreme" || a == "--extreme-150" ||
                                 a == "--extreme-125" || a == "--extreme-110";
            if (extreme || a == "--smooth-fpv" || a == "--balanced") {
                if (medium || cinemaScale || balanced)
                    throw std::invalid_argument(usage);
                cinemaScale = !extreme ? 0 : a == "--extreme-110" ? 110 : a == "--extreme-125" ? 125 : 150;
                balanced = !extreme;
                taa = true;
                continue;
            }
            if (a == "--taa" || a == "--medium" || a == "--noel") {
                noel |= a == "--noel";
                medium |= a == "--medium" || noel;
                taa = true;
                continue;
            }
            if (a == "--eco") {
                eco = true;
                continue;
            }
            if (chosen)
                throw std::invalid_argument(usage);
            chosen = true;
            if (a == "--rivoli" || a == "--benchmark-rivoli" || a == "--benchmark-paris" ||
                a == "--benchmark-perth" || a == "--benchmark-alpine") {
                alpine = a == "--benchmark-alpine";
                paris = !alpine && a != "--benchmark-perth";
                rivoli = a == "--rivoli" || a == "--benchmark-rivoli";
                demo = true;
                bench = a != "--rivoli";
                site = rivoli ? 16 : 0;
            } else if (a == "--derniere-rame") {
                lastTrain = true;
            } else if (a == "--charonne" || a == "--charonne-100" || a == "--lappe") {
                charonne = a == "--lappe" ? 3 : a == "--charonne-100" ? 2 : 1;
            } else if (a == "--barbes") {
                barbes = true;
            } else if (a == "--clignancourt") {
                clignancourt = true;
            } else if (a == "--jules-joffrin" || a == "--joffrin") {
                joffrin = true;
            } else if (a == "--pere-lachaise") {
                lachaise = true;
            } else if (a == "--gambetta") {
                gambetta = true;
            } else if (a == "--gare-de-lyon") {
                lyonForecourt = true;
            } else if (a == "--montorgueil" || a == "--rue-montmartre") {
                site = int(parisSites.size()) + (a == "--rue-montmartre");
            } else if (a == "--grand-cerf" || a == "--bourg-abbe") {
                site = int(parisSites.size()) + (a == "--grand-cerf" ? street_pads::dussoubs : street_pads::palestro);
            } else if (a == "--panoramas" || a == "--verdeau") {
                site = int(parisSites.size()) + (a == "--panoramas" ? street_pads::panoramas : street_pads::verdeau);
            } else if (a == "--saint-eustache" || a == "--porte-louvre") {
                site = int(parisSites.size()) + (a == "--saint-eustache" ? street_pads::turbigo : street_pads::louvre);
            } else if (a == "--perth" || a == "--paris" || a == "--lac" || a == "--alpine") {
                alpine = a == "--lac" || a == "--alpine";
                paris = a == "--paris";
                if (i + 1 < argc && argv[i + 1][0] != '-') {
                    std::string_view value(argv[++i]);
                    auto [ptr, ec] = std::from_chars(value.begin(), value.end(), site);
                    if (ec != std::errc{} || ptr != value.end() || site <= 0 ||
                        site > int(alpine  ? alpineSites.size()
                                   : paris ? parisSites.size()
                                           : perthSites.size()))
                        throw std::invalid_argument(usage);
                    --site;
                }
            } else
                throw std::invalid_argument(usage);
        }
        if (charonne && (!paris || demo || bench || lastTrain || barbes || joffrin || clignancourt ||
                         gambetta || lachaise || lyonForecourt || districtTour))
            throw std::invalid_argument(usage);
        if ((lyonForecourt || gambetta || lachaise || joffrin || clignancourt || barbes || lastTrain) && demo)
            throw std::invalid_argument(usage);
        if (lastTrain && (eco || noel))
            throw std::invalid_argument(usage);
        if (((cinemaScale || balanced) && (medium || bench || eco)) || (medium && eco) || (noel && bench) || (bench && !paris && !medium) ||
            (bench && argc != 2 && !(argc == 3 && taa)))
            throw std::invalid_argument(usage);
        medium |= cinemaScale || balanced;
    }
};

inline std::string stamp() {
    return std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::system_clock::now().time_since_epoch())
                              .count());
}

struct Display {
    SDL_Window *window = nullptr;
    SDL_GPUDevice *dev = nullptr;
    SDL_GPUTexture *offscreen = nullptr;
    static constexpr Uint32 testWidth = ik::gpu::BenchmarkSurface::width,
                            testHeight = ik::gpu::BenchmarkSurface::height;
    bool claimed = false;
    SDL_GPUTextureFormat color{};
    std::string renderer, driver, video;
    void verify(bool bench) {
        auto props =
            requireGPU(SDL_GetGPUDeviceProperties(dev), tr("Identité du périphérique", "GPU identification"));
        std::string device = SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_NAME_STRING, "");
        std::string vendor = SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_DRIVER_NAME_STRING, "");
        const auto *name = SDL_GetGPUDeviceDriver(dev);
        if (!name || std::string_view(name) != "vulkan" || device.empty() || softwareRenderer(device) ||
            softwareRenderer(vendor))
            throw std::runtime_error(tr("Vulkan matériel requis • ", "Hardware Vulkan required • ") + device +
                                     " / " + vendor);
        if (!renderer.empty() && (device != renderer || vendor != driver))
            throw std::runtime_error(
                tr("Le périphérique actif a changé pendant le test", "GPU changed during the test"));
        renderer = device;
        driver = vendor;
        video = SDL_GetCurrentVideoDriver();
        std::cout << tr("Contrôle Vulkan • ", "Vulkan check • ") << video << " • " << renderer << " • "
                  << driver << std::endl;
        std::ifstream pin("local/benchmark-gpu.txt");
        std::string model;
        if (std::filesystem::exists("local/benchmark-gpu.txt") &&
            (!std::getline(pin, model) || model.empty()))
            throw std::runtime_error(
                tr("Fichier local/benchmark-gpu.txt invalide", "Invalid local/benchmark-gpu.txt file"));
        if (!benchmarkRendererAllowed(renderer, model))
            throw std::runtime_error(tr("Périphérique attendu • ", "Expected GPU • ") + model +
                                     tr(" • Vulkan a sélectionné ", " • Vulkan selected ") + renderer);
        if (bench &&
            (video != "wayland" || !radeon780MRenderer(renderer) ||
             (SDL_strcasecmp(driver.c_str(), "radv") && SDL_strcasecmp(driver.c_str(), "Mesa RADV"))))
            throw std::runtime_error("Mesure réservée à la Radeon 780M / RADV sous Wayland");
    }

    void init(bool bench, bool medium, bool fullscreen, bool renderOnly, bool hidden = false) {
        SDL_SetAppMetadata("IKAROS", nullptr, "io.github.Nide96.IKAROS");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_ENHANCED_REPORTS, "auto");
        requireGPU(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS), tr("SDL vidéo", "SDL video"));
        if (!bench) {
            if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
                std::cerr << SDL_GetError() << "\n";
            if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
                std::cerr << SDL_GetError() << "\n";
        }
        auto props =
            requireGPU(SDL_CreateProperties(), tr("Création du périphérique", "Creating GPU device"));
        SDL_SetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, "vulkan");
        // Match glslc --target-env=vulkan1.1 (SPIR-V 1.3). SDL defaults
        // to 1.0. Use the packed version without requiring Vulkan headers.
        SDL_GPUVulkanOptions vulkan{};
        vulkan.vulkan_api_version = (1u << 22) | (1u << 12);
        SDL_SetPointerProperty(props, SDL_PROP_GPU_DEVICE_CREATE_VULKAN_OPTIONS_POINTER, &vulkan);
        SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, true);
        SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_VULKAN_REQUIRE_HARDWARE_ACCELERATION_BOOLEAN,
                               true);
        SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN,
                               !bench && SDL_GetHintBoolean("IKAROS_GPU_DEBUG", false));
        dev = SDL_CreateGPUDeviceWithProperties(props);
        SDL_DestroyProperties(props);
        requireGPU(dev, tr("Création du périphérique SDL GPU / Vulkan", "Creating SDL GPU / Vulkan device"));
        verify(bench);
        if (renderOnly) {
            // Explicit offscreen bench only. Same Vulkan device checks as
            // fullscreen. A missing window can never trigger this implicitly.
            SDL_GPUTextureCreateInfo ci{};
            ci.type = SDL_GPU_TEXTURETYPE_2D;
            ci.format = color = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
            ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            ci.width = testWidth;
            ci.height = testHeight;
            ci.layer_count_or_depth = ci.num_levels = 1;
            offscreen = requireGPU(SDL_CreateGPUTexture(dev, &ci), "Cible de mesure hors écran");
            return;
        }
        SDL_Rect area{0, 0, 1680, 1050};
        SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area);
        int width = std::clamp(int(std::min(area.w * .83, area.h * 1.38)), 800, 1600);
        window = requireGPU(
            SDL_CreateWindow("IKAROS • SDL GPU / Vulkan", width, width * 5 / 8,
                             SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_VULKAN |
                                 (fullscreen ? SDL_WINDOW_FULLSCREEN : 0) | (hidden ? SDL_WINDOW_HIDDEN : 0)),
            tr("Fenêtre Vulkan", "Vulkan window"));
        SDL_SetWindowMinimumSize(window, 800, 500);
        claimed = requireGPU(SDL_ClaimWindowForGPUDevice(dev, window),
                             tr("Présentation Vulkan", "Vulkan presentation"));
        if (bench) {
            requireGPU(SDL_SetGPUSwapchainParameters(dev, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                                     SDL_GPU_PRESENTMODE_IMMEDIATE),
                       "Présentation immédiate");
        }
        if (medium && !bench && SDL_WindowSupportsGPUPresentMode(dev, window, SDL_GPU_PRESENTMODE_MAILBOX))
            requireGPU(SDL_SetGPUSwapchainParameters(dev, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                                     SDL_GPU_PRESENTMODE_MAILBOX),
                       tr("Présentation adaptative", "Adaptive presentation"));
        color = SDL_GetGPUSwapchainTextureFormat(dev, window);
        if (color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM && color != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM)
            throw std::runtime_error(
                tr("Surface de présentation SDR non disponible", "SDR presentation surface unavailable"));
        if (bench)
            settleScreen();
    }
    void settleScreen() {
        // Wayland maps a surface on its first commit. A tiling compositor can
        // still assign the initial tiled extent before accepting fullscreen.
        const auto deadline = SDL_GetTicks() + 7000;
        ik::gpu::BenchmarkSurface surface;
        Uint32 w = 0, h = 0;
        for (int i = 0;; ++i) {
            SDL_Event e;
            while (SDL_PollEvent(&e))
                if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                    (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                    throw std::runtime_error("Test annulé");
            auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Ouverture de la surface");
            SDL_GPUTexture *swap = nullptr;
            requireGPU(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &swap, &w, &h), "Surface Wayland");
            if (swap) {
                SDL_GPUColorTargetInfo clear{};
                clear.texture = swap;
                clear.clear_color = {.024f, .05f, .064f, 1};
                clear.load_op = SDL_GPU_LOADOP_CLEAR;
                clear.store_op = SDL_GPU_STOREOP_STORE;
                auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, &clear, 1, nullptr), "Accueil");
                SDL_EndGPURenderPass(pass);
            }
            requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Ouverture de la fenêtre");
            int pixelWidth = 0, pixelHeight = 0;
            requireGPU(SDL_GetWindowSizeInPixels(window, &pixelWidth, &pixelHeight), "Taille de la fenêtre");
            const bool fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
            if (surface.ready(SDL_GetTicks(), swap && fullscreen, w, h, pixelWidth, pixelHeight))
                break;
            if (i == 0 || (i == 10 && !surface.frames)) {
                requireGPU(SDL_SetWindowFullscreen(window, true), "Plein écran");
                // A second output can own the initial surface. Request the
                // already active 16:10 desktop, never switch display modes.
                // The acquired swapchain extent remains authoritative.
                if (i == 10 && (w != testWidth || h != testHeight)) {
                    int count = 0;
                    auto *ids = SDL_GetDisplays(&count);
                    for (int j = 0; ids && j < count; ++j) {
                        const auto *mode = SDL_GetCurrentDisplayMode(ids[j]);
                        if (mode && std::lround(mode->w * mode->pixel_density) == 1920 &&
                            std::lround(mode->h * mode->pixel_density) == 1200) {
                            const int center = SDL_WINDOWPOS_CENTERED_DISPLAY(ids[j]);
                            SDL_SetWindowPosition(window, center, center);
                            break;
                        }
                    }
                    SDL_free(ids);
                }
                SDL_SyncWindow(window);
            }
            if (SDL_GetTicks() > deadline)
                throw std::runtime_error("Plein écran Wayland 1920 × 1200 indisponible, reçu " +
                                         std::to_string(w) + " × " + std::to_string(h));
            SDL_Delay(16);
        }
    }
    ~Display() {
        if (offscreen)
            SDL_ReleaseGPUTexture(dev, offscreen);
        if (claimed)
            SDL_ReleaseWindowFromGPUDevice(dev, window);
        if (window)
            SDL_DestroyWindow(window);
        if (dev)
            SDL_DestroyGPUDevice(dev);
        SDL_Quit();
    }
};

struct Game {
    Display &d;
    Renderer draw;
    Pilot pilot;
    bool scenePrepared = false;
    struct Timings {
        double record, wait, acquire;
    } lastCosts{};
    Uint64 limiterNs = 0;
    int maxFps = 0;
    bool showFps = false;
    float fps = 0;
    static Pilot loadPilot(Renderer &draw, const Options &options) {
        // Flight::launchCity reads the shared collision map. Let the renderer
        // schedule that read alongside pipeline creation before the first use.
        draw.taa = options.taa;
        draw.medium = options.medium;
        draw.budget = Budget::preset(options.quality());
        if (options.bench && !draw.treeCompute())
            throw std::runtime_error("Le test nécessite la sélection GPU des arbres");
        draw.init();
        startup::signal(startup::Stage::Terrain);
        return Pilot(options.paris, options.site, options.demo, options.rivoli, options.dynamicWorld(),
                     options.alpine, options.facades || options.bridgeTest || options.longFlight != nullptr || options.makePreviews || options.verrieresSport || options.blueTest || options.trainTest || options.streetTest || options.mysteryTest || options.urbanTest);
    }
    Game(Display &display, const Options &options)
        : d(display), draw(d.dev, options.paris, d.color, options.eco, options.alpine),
          pilot(loadPilot(draw, options)) {
        HudLayout::fromLauncher = options.configured.has_value() || options.verrieresSport;
        if (options.configured) {
            const auto &s = *options.configured;
            pilot.configure(s);
            showFps = s.fps;
            maxFps = s.maxFps;
        } else if (options.noel) {
            pilot.lighting = 2;
            pilot.weather = options.paris || options.alpine ? 2 : 0;
        } else if (options.bench && options.medium)
            // Keep historical workloads comparable. Quality presets alone
            // must never start rain or snow in free flight or a demo.
            pilot.weather = 3;
        if (options.lastTrain) {
            pilot.startLastTrain();
            showFps = true;
        } else if (options.charonne) {
            pilot.startCharonne(options.charonne);
            showFps = true;
        } else if (options.barbes) {
            pilot.startBarbes();
            showFps = true;
        } else if (options.clignancourt) {
            pilot.startClignancourt();
            showFps = true;
        } else if (options.joffrin) {
            pilot.startJoffrin();
            showFps = true;
        } else if (options.lachaise) {
            pilot.startLachaise();
            showFps = true;
        } else if (options.gambetta) {
            pilot.startGambetta();
            showFps = true;
        } else if (options.lyonForecourt) {
            pilot.startLyon();
            showFps = true;
        }
        if (!options.bench && !pilot.demo && pilot.follow.mission.elevated)
            pilot.follow.best = passport::LastTrain::load();
        std::cout << "IKZ1 • " << draw.localZones() << " • " << draw.localBytes() << " B" << std::endl;
        // A missing or stale optional volume must never prevent manual play.
        // Evidence for these workloads must use the complete light set.
        if (options.facades || options.discoveryTest || options.mysteryTest || options.streetTest || options.trainTest || options.blueTest || options.verrieresSport || options.longFlight || options.makePreviews || options.gares || options.canal || options.galeries || options.boulevards || options.vivienne) {
            const unsigned map = options.alpine ? 3 : options.paris ? 1 : 2;
            size_t expected = 0;
            for (const auto &volume : ik::gpu::local::volumes)
                if (volume.map == map)
                    expected += volume.bytes();
            if (!expected || draw.localBytes() != expected)
                throw std::runtime_error("Éclairage local incomplet pour la validation de la carte");
        }
        if (options.paris)
            std::cout << "Paris • " << (draw.compressedFacades() ? "BC7" : "RGBA8") << " • IKO1 "
                      << draw.cachedBlocks() << " • Rivoli " << (draw.galleryBytes() ? "IKM1" : "base")
                      << std::endl;
        std::cout << "IKAROS " << version << " • SDL GPU / Vulkan • MSAA " << (1u << draw.samples) << "×"
                  << (options.profiles ? tr(" • Comparatif sans limiteur", " • Uncapped comparison")
                      : options.cinemaScale == 110 ? tr(" • Extrême 110 %", " • Extreme 110%")
                      : options.cinemaScale == 125 ? tr(" • Extrême 125 %", " • Extreme 125%")
                      : options.cinemaScale == 150 ? tr(" • Extrême 150 %", " • Extreme 150%")
                      : options.balanced ? tr(" • Équilibré", " • Balanced")
                      : draw.medium ? tr(" • Moyen • 60 FPS", " • Medium • 60 FPS")
                      : pilot.traffic ? " • Standard"
                                      : "");
        std::cout << " • " << (pilot.f.paris ? "Paris" : pilot.f.perth ? "Perth" : "Val d’Or")
                  << tr(" • Trafic dynamique ", " • Dynamic traffic ")
                  << (pilot.traffic ? tr("actif", "on") : tr("inactif", "off"));
        if (pilot.f.rush.active)
            std::cout << " • " << pilot.f.rush.route().key;
        if (maxFps)
            std::cout << tr(" • FPS max ", " • Max FPS ") << maxFps;
        else if (!options.profiles && (options.cinemaScale || options.balanced || options.configured))
            std::cout << tr(" • sans limiteur", " • uncapped");
        std::cout << std::endl;
    }

    // Only screenshots and untimed stability checks read back. The
    // swapchain is write-only, so use a separate colour target.
    bool photoWritten = false;
    std::string photoFile;
    void capture(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *swap, Uint32 w, Uint32 h, const std::string &file,
                 bool clean, std::vector<Uint8> *water, stability::Frame *probe) {
        SDL_GPUTextureCreateInfo ci{};
        ci.type = SDL_GPU_TEXTURETYPE_2D;
        ci.format = d.color;
        ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ci.width = w;
        ci.height = h;
        ci.layer_count_or_depth = ci.num_levels = 1;
        auto *shot = requireGPU(SDL_CreateGPUTexture(d.dev, &ci), tr("Image témoin", "Screenshot target"));
        draw.draw(cmd, shot, w, h, pilot, clean, showFps, fps);
        SDL_GPUBlitInfo blit{};
        blit.source = {shot, 0, 0, 0, 0, w, h};
        blit.destination = {swap, 0, 0, 0, 0, w, h};
        blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
        SDL_BlitGPUTexture(cmd, &blit);
        auto *src = probe ? draw.temporalImage() : shot;
        // History uses the internal resolution. Screenshots and water use the output.
        if (!src)
            throw std::runtime_error("Lecture temporelle impossible");
        const auto size = draw.activeExtents();
        const Uint32 rw = probe ? size[0] : w, rh = probe ? size[1] : h;
        Transfer download(d.dev, size_t(rw) * rh * 4);
        SDL_GPUTextureRegion from{src, 0, 0, 0, 0, 0, rw, rh, 1};
        SDL_GPUTextureTransferInfo to{download.buffer, 0, rw, rh};
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), tr("Lecture de la capture", "Reading screenshot"));
        SDL_DownloadFromGPUTexture(copy, &from, &to);
        SDL_EndGPUCopyPass(copy);
        auto *fence = requireGPU(SDL_SubmitGPUCommandBufferAndAcquireFence(cmd),
                                 tr("Envoi de la capture", "Submitting screenshot"));
        bool ready = SDL_WaitForGPUFences(d.dev, true, &fence, 1);
        SDL_ReleaseGPUFence(d.dev, fence);
        SDL_ReleaseGPUTexture(d.dev, shot);
        requireGPU(ready, tr("Lecture de la capture", "Reading screenshot"));
        auto *bytes = requireGPU(SDL_MapGPUTransferBuffer(d.dev, download.buffer, false),
                                 tr("Pixels de la capture", "Screenshot pixels"));
        if (probe) {
            probe->camera = {pilot.vpReverse(float(w) / h),
                             pilot.eye,
                             pilot.dir,
                             pilot.vertical,
                             pilot.sceneTime(),
                             pilot.fov,
                             pilot.lighting,
                             pilot.weather,
                             pilot.f.paris,
                             pilot.demo,
                             pilot.f.crashed,
                             pilot.christmas,
                             pilot.viewId(),
                             {}};
            probe->read(static_cast<const Uint8 *>(bytes), int(rw), int(rh),
                        d.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM ? 2 : 0);
            SDL_UnmapGPUTransferBuffer(d.dev, download.buffer);
            return;
        }
        if (water) {
            const auto *pixels = static_cast<const Uint8 *>(bytes);
            const int r = d.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM ? 2 : 0;
            water->clear();
            for (unsigned y = h / 2; y < 7 * h / 8; y += 2)
                for (unsigned x = w / 8; x < 7 * w / 8; x += 2) {
                    const Uint8 *p = pixels + 4 * (y * w + x);
                    water->push_back(Uint8((54 * p[r] + 183 * p[1] + 19 * p[2 - r]) >> 8));
                }
            SDL_UnmapGPUTransferBuffer(d.dev, download.buffer);
            return;
        }
        // Some pipelines use alpha for motion rejection or coverage. PNGs
        // represent the opaque image seen on the SDR swapchain.
        for (size_t i = 3; i < size_t(w) * h * 4; i += 4)
            static_cast<Uint8 *>(bytes)[i] = 255;
        png_image img{};
        img.version = PNG_IMAGE_VERSION;
        img.width = w;
        img.height = h;
        img.format = d.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM ? PNG_FORMAT_BGRA : PNG_FORMAT_RGBA;
        bool written = png_image_write_to_file(&img, file.c_str(), false, bytes, 0, nullptr);
        SDL_UnmapGPUTransferBuffer(d.dev, download.buffer);
        png_image_free(&img);
        if (pilot.photo.active() || pilot.mysteryGame.active()) {
            photoWritten = written;
            if (!written)
                return;
        }
        if (!written)
            throw std::runtime_error(tr("Impossible d’écrire ", "Could not write ") + file);
        std::cout << tr("Capture • ", "Screenshot • ") << file << std::endl;
    }
    void prepareScene() {
        // Use the final pad / replay pose, not the default constructor pose.
        // Never feed one-off loading time into the flight's dynamic resolution.
        if (scenePrepared)
            return;
        draw.prepareLaunch(pilot.eye);
        startup::signal(startup::Stage::Frame);
        if (d.window && startup::active())
            requireGPU(SDL_ShowWindow(d.window), tr("Ouverture du vol", "Showing flight"));
        scenePrepared = true;
    }
    bool frame(bool bench, const std::string &shot = {}, bool withHud = false, Uint64 start = 0,
               std::vector<Uint8> *water = nullptr, FlightCapture *record = nullptr,
               stability::Frame *probe = nullptr, FrameTrace *trace = nullptr) {
        if (!scenePrepared) {
            prepareScene();
            if (start)
                start = SDL_GetTicksNS();
        }
        auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(d.dev), tr("Commandes Vulkan", "Vulkan commands"));
        markFrame(trace, FrameTrace::Command);
        SDL_GPUTexture *swap = d.offscreen;
        Uint32 w = Display::testWidth, h = Display::testHeight;
        Uint64 acquireTime = 0;
        if (!d.offscreen) {
            const auto waiting = SDL_GetTicksNS();
            requireGPU(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, d.window, &swap, &w, &h),
                       tr("Surface de présentation", "Presentation surface"));
            acquireTime = SDL_GetTicksNS() - waiting;
        }
        markFrame(trace, FrameTrace::Acquire);
        if (!swap || !w || !h) {
            requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Suspension");
            return false;
        }
        if (bench && (w != Display::testWidth || h != Display::testHeight)) {
            SDL_SubmitGPUCommandBuffer(cmd);
            throw std::runtime_error("Le test demande 1920 × 1200, reçu " + std::to_string(w) + " × " +
                                     std::to_string(h));
        }
        const bool finished = pilot.follow.mission.done;
        pilot.followFrame(float(w) / h);
        const auto &tracking = pilot.follow.mission;
        if (!bench && !pilot.demo && pilot.follow.enabled && !pilot.follow.reference && !finished &&
            tracking.done && !tracking.interrupted()) {
            if (tracking.elevated) {
                if (!pilot.follow.finish(true))
                    std::cerr << "IKAROS • Dernière rame • Écriture du record impossible\n";
            } else if (!passport::saveTrain(tracking.score.total(), &pilot.follow.reward)) {
                std::cerr << "IKAROS • Saint-Lazare • Écriture du record impossible\n";
            }
        }
        auto &photo = pilot.photo;
        if (photo.active() && !pilot.paused && !pilot.f.crashed)
            photo.mission.sample(pilot.f, pilot.eye, pilot.dir, pilot.vertical, pilot.fov, float(w) / h);
        auto &session = pilot.mysteryGame;
        auto &m = session.mission;
        if (session.active() && !pilot.paused && !pilot.f.crashed)
            m.sample(pilot.f, pilot.eye, pilot.dir, pilot.vertical, pilot.fov, float(w) / h, session.request);
        if (std::exchange(session.request, false) && session.active() && !pilot.paused &&
            !pilot.f.crashed && !pilot.f.grounded) {
            photoWritten = false;
            photoFile = "captures/paris-mystere-" + stamp() + ".png";
            capture(cmd, swap, w, h, photoFile, true, nullptr, nullptr);
            session.error = !photoWritten;
            if (photoWritten) {
                if (!bench && !pilot.demo)
                    session.record(photoFile);
                pilot.finishPhoto();
            }
        } else if (photo.request && !pilot.paused && photo.mission.ready()) {
            photoWritten = false;
            photo.request = false;
            photoFile = "captures/heure-bleue-" + stamp() + ".png";
            capture(cmd, swap, w, h, photoFile, true, nullptr, nullptr);
            photo.error = !photoWritten;
            if (photoWritten) {
                if (!bench && !pilot.demo && !photo.referenceLens &&
                    !passport::saveBlue(photo.mission.score.total(), photoFile, &photo.reward))
                    std::cerr << "IKAROS • Heure bleue • Écriture du record impossible\n";
                pilot.finishPhoto();
            }
        } else if (!shot.empty() || water || probe)
            capture(cmd, swap, w, h, shot, bench && !withHud, water, probe);
        else {
            photo.request = false;
            draw.draw(cmd, record ? record->image : swap, w, h, pilot, bench && !withHud, showFps, fps,
                      trace);
            if (record)
                record->copy(cmd, swap);
            if ((draw.medium && start) || d.offscreen) {
                // Untimed on-screen preparation is drained once by the caller.
                // Per-pose fences there starve the GPU during large route cuts.
                // Finish one image before sampling input again. Keep the display
                // wait in the frame interval but out of the adaptation signal.
                auto *fence = requireGPU(SDL_SubmitGPUCommandBufferAndAcquireFence(cmd),
                                         tr("Image Vulkan", "Vulkan frame"));
                // This only warms the spatial cache. The normal 480 Hz queries
                // remain authoritative. Include CPU work in the host interval.
                if (!bench || pilot.f.rush.active || pilot.follow.mission.elevated) {
                    try {
                        pilot.warmContacts();
                    } catch (...) {
                        SDL_ReleaseGPUFence(d.dev, fence);
                        throw;
                    }
                }
                const auto issued = SDL_GetTicksNS();
                markFrame(trace, FrameTrace::Submit);
                const bool ready = SDL_WaitForGPUFences(d.dev, true, &fence, 1);
                SDL_ReleaseGPUFence(d.dev, fence);
                requireGPU(ready, tr("Fin du rendu", "Waiting for rendering"));
                if (record)
                    record->send();
                const auto rendered = SDL_GetTicksNS();
                markFrame(trace, FrameTrace::Wait);
                if (!start)
                    return true;
                // Host intervals only. Queue execution can overlap recording.
                lastCosts = {double(issued - start - acquireTime) * 1.e-6,
                             double(rendered - issued) * 1.e-6, double(acquireTime) * 1.e-6};
                if (!draw.medium)
                    return true;
                if (!pilot.paused && rendered >= start + acquireTime)
                    draw.budget.observe(double(rendered - start - acquireTime) * 1.e-6);
                if (auto ns = draw.budget.waitNs(start, rendered)) {
                    limiterNs += ns;
                    SDL_DelayPrecise(ns);
                }
            } else {
                requireGPU(SDL_SubmitGPUCommandBuffer(cmd), tr("Image Vulkan", "Vulkan frame"));
                if (bench && start)
                    lastCosts = {double(SDL_GetTicksNS() - start - acquireTime) * 1.e-6, 0.,
                                 double(acquireTime) * 1.e-6};
            }
        }
        return true;
    }
    // Guided camera, independent of the pilot's flight log and control settings.
    void visitQuarter() {
        const quartier::Path route;
        pilot.hud = false;
        pilot.f.streetOffset = 0;
        pilot.observePose(route.pose(0.), 10.);
        prepareScene();
        SDL_HideCursor();
        double distance = 0., time = 0.;
        bool paused = false, first = true;
        auto previous = SDL_GetTicksNS();
        while (distance < route.length()) {
            SDL_Event e{};
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                    return;
                const bool key = e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat;
                const bool pad = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && pilot.radio.accepts(e.gbutton);
                if ((key && e.key.key == SDLK_ESCAPE) || (pad && e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST))
                    return;
                if ((key && e.key.key == SDLK_SPACE) || (pad && e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH))
                    paused = !paused;
                if ((key && e.key.key == SDLK_R) || (pad && e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST)) {
                    time = distance = 0.;
                    paused = false;
                }
                if (e.type == SDL_EVENT_GAMEPAD_ADDED || e.type == SDL_EVENT_GAMEPAD_REMOVED)
                    pilot.radio.scan();
            }
            const auto now = SDL_GetTicksNS();
            double dt = std::min(.05, double(now - previous) * 1.e-9);
            previous = now;
            if (paused || (SDL_GetWindowFlags(d.window) & SDL_WINDOW_MINIMIZED)) {
                SDL_Delay(12);
                continue;
            }
            time += dt;
            distance = std::min(route.length(), distance + route.speed(distance) * dt);
            pilot.observePose(route.pose(distance), time + 10.);
            if (!frame(false, {}, false, now)) {
                SDL_Delay(12);
            } else if (first) {
                startup::signal(startup::Stage::Ready);
                first = false;
            }
        }
    }
    void play(bool &starting) {
        if (!HudLayout::fromLauncher)
            std::cout << tr(usage, englishUsage);
        prepareScene();
        bool first = true;
        Uint64 prev = SDL_GetTicksNS();
        double period = 0;
        int n = 0;
        std::string file;
        flight_stats::Recorder journal;
        rcn3::Bridge dji(rcn3::Bridge::requested());
        while (!pilot.quit) {
            dji.tick();
            const bool wasFlying = !pilot.paused && !pilot.demo;
            const Uint64 frameStart = maxFps ? SDL_GetTicksNS() : 0;
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                const bool editing = pilot.navigation.editing;
                if (!pilot.navigation.expanded && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                    if (e.key.key == SDLK_T) {
                        draw.taa = !draw.taa;
                        SDL_SetWindowTitle(d.window, draw.taa ? "IKAROS • SDL GPU / Vulkan • TAA"
                                                              : "IKAROS • SDL GPU / Vulkan");
                    }
                    if (e.key.key == SDLK_F11)
                        SDL_SetWindowFullscreen(d.window,
                                                !(SDL_GetWindowFlags(d.window) & SDL_WINDOW_FULLSCREEN));
                    if (e.key.key == SDLK_F9)
                        showFps = !showFps;
                    if (e.key.key == SDLK_F12 && !pilot.photo.active() && !pilot.mysteryGame.active())
                        file = "captures/sdlgpu-vol-" + stamp() + ".png";
                }
                pilot.event(e);
                if (editing != pilot.navigation.editing)
                    nav::mapTextInput(d.window, pilot.navigation.editing);
            }
            if (pilot.quit)
                break;
            Uint64 now = SDL_GetTicksNS();
            double dt = double(now - prev) * 1.e-9;
            prev = now;
            const bool editing = pilot.navigation.editing;
            const flight_stats::Recorder::Counters before(pilot.f);
            pilot.advance(dt);
            if (!pilot.demo)
                journal.observe(before, pilot.f);
            if (editing != pilot.navigation.editing)
                nav::mapTextInput(d.window, pilot.navigation.editing);
            if (frame(false, file, false, now)) {
                if (first)
                    study::note("vulkan");
                pilot.studyFrame();
                starting = false;
                if (first) {
                    startup::signal(startup::Stage::Ready);
                    first = false;
                }
                file.clear();
                period += dt;
                ++n;
                if (period > .45) {
                    fps = float(n / period);
                    period = 0;
                    n = 0;
                }
                // Keep the software wait out of the adaptive rendering cost.
                limiterNs += limitFrame(maxFps, frameStart);
            } else
                SDL_Delay(20);
            if (wasFlying && (pilot.paused || pilot.demo))
                journal.flush();
        }
        journal.flush();
    }

    // Matched animation times at a fixed camera, outside every timed interval.
    // The second difference rejects constant motion and isolates rapid changes.
    void waterStability(const std::string &id) {
        std::ofstream out("runs/reflets-" + id + ".csv");
        out << "taa,frame,samples,mean_abs_delta,mean_abs_second_delta,second_delta_over_16\n";
        const double start = pilot.f.flying;
        std::vector<Uint8> a, b, now;
        for (bool filter : {false, true}) {
            draw.taa = filter;
            for (int i = 0; i < 30; ++i) {
                pilot.f.flying = start + i / 60.;
                if (!frame(true, {}, false, 0, &now) || now.empty())
                    throw std::runtime_error("Lecture de la surface indisponible");
                if (i >= 6) {
                    uint64_t delta = 0, second = 0, jumps = 0;
                    for (size_t j = 0; j < now.size(); ++j) {
                        delta += std::abs(int(now[j]) - b[j]);
                        const int d = std::abs(int(now[j]) - 2 * b[j] + a[j]);
                        second += d;
                        jumps += d > 16;
                    }
                    out << filter << ',' << i << ',' << now.size() << ',' << double(delta) / now.size()
                        << ',' << double(second) / now.size() << ',' << jumps << '\n';
                }
                a.swap(b);
                b.swap(now);
            }
        }
        pilot.f.flying = start;
        draw.taa = false;
        if (!out.flush())
            throw std::runtime_error("Écriture du contrôle des reflets impossible");
    }

    // Separate from the 30 s route, including TAA counters and adaptive cost.
    // First isolate the rotor contribution on a locked camera, then descend
    // in FPV with the entire lower part of the frame occupied by water.
    void checkWater(const std::string &id, bool withTaa, const auto &active) {
        const auto previous = draw.budget;
        pilot.weather = 0;
        pilot.lighting = 1;
        pilot.route(11.);
        auto &f = pilot.f;
        const V at(f.a.p.x, 0., f.a.p.z);
        const double hover = f.c.maxRPM * std::sqrt(gravity * f.c.totalMass() / (4. * f.c.maxN));
        const auto motors = [&](double rpm) { f.rpm.fill(f.a.rpm = rpm); };
        const auto still = [&](const char *name) {
            if (!frame(true, "captures/" + id + name + ".png"))
                throw std::runtime_error("Vue de l’eau indisponible");
        };
        draw.taa = false;
        f.wind = V(0);
        f.a = {};
        f.a.p = at + .55 * up;
        pilot.eye = F(at) + F(0, 1.16, 1.87);
        pilot.dir = glm::normalize(F(0, -.48, -1));
        pilot.vertical = F(up);
        pilot.fov = 58.f;
        motors(0.);
        still("-eau-calme");
        waterStability(id);
        motors(hover);
        still("-eau");
        f.a.p.y = 1.15;
        pilot.lookDown(true);
        still("-eau-verticale");
        pilot.lookDown(false);
        pilot.vertical = F(up);
        draw.taa = withTaa;
        struct Point {
            double height, intensity, ms, work;
        };
        std::array<Point, 150> points{};
        auto pose = [&](double t) {
            f.flying = 11. + t;
            f.a.p = at + (3.6 - 3.28 * sm(0., 1.8, t)) * up + t * ahead;
            f.a.v = ahead;
            pilot.eye = F(f.a.p) + .101f * F(ahead) + .012f * F(up);
            pilot.dir = glm::normalize(F(0, -.38, -1));
            pilot.fov = 79.f;
        };
        for (;;) {
            while (!active())
                SDL_Delay(80);
            pose(0.);
            for (int i = 0; i < 8; ++i)
                if (!frame(true))
                    throw std::runtime_error("Survol de l’eau indisponible");
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation du survol");
            draw.budget.resetHistory();
            Uint64 prev = SDL_GetTicksNS();
            size_t i = 0;
            while (i < points.size() && active()) {
                pose(double(i) / 60.);
                if (!frame(true, {}, false, prev))
                    break;
                const Uint64 now = SDL_GetTicksNS();
                points[i++] = {f.a.p.y, draw.washIntensity(), (now - prev) * 1.e-6, draw.budget.lastMs};
                prev = now;
            }
            if (i == points.size())
                break;
        }
        if (points.front().intensity != 0. || points.back().intensity < .5)
            throw std::runtime_error("Souffle des hélices incohérent pendant la descente");
        still("-eau-fpv");
        draw.budget = previous;
        draw.taa = false;
        std::ofstream csv("runs/eau-" + id + ".csv");
        csv << std::setprecision(12) << "frame,height_m,intensity,ms,work_ms\n";
        size_t i = 0;
        for (auto &p : points)
            csv << i++ << ',' << p.height << ',' << p.intensity << ',' << p.ms << ',' << p.work << '\n';
        if (!csv.flush())
            throw std::runtime_error("Écriture du survol impossible");
    }

    // Eight-tenths of a second centred on the costly cinema segment. Same
    // poses, quality, TAA, weather and 100% dimensions. Record the work and
    // acquire separately. No samples enter the regular route or camera CSV.
    void checkMirrorCost(const std::string &id, const auto &active) {
        const auto saved = draw.budget;
        pilot.selectCamera(2);
        pilot.lighting = 1;
        pilot.weather = 0;
        std::ofstream csv("runs/miroir-" + id + ".csv");
        csv << "pass,mirror_samples,frame,scene_pct,mirror_pct,ms,work_ms,record_ms,wait_ms,acquire_ms,near_"
               "updated,mode,mirror_rows\n"
            << std::setprecision(10);
        struct Cost {
            double ms, work;
            Timings costs;
            bool near;
            int lines;
        };
        for (unsigned pass = 0; pass < 4; ++pass) {
            const bool radial = pass == 0 || pass == 3;
            draw.referenceReflection(radial);
            const std::string mode = radial ? "radial" : "visible";
            std::array<Cost, 48> rows;
            for (;;) {
                while (!active())
                    SDL_Delay(80);
                for (unsigned i = 0; i < 10; ++i) {
                    draw.taa = i != 0;
                    draw.budget.resetHistory();
                    pilot.route(22. + i / 60.);
                    if (!frame(true))
                        throw std::runtime_error("Préparation du reflet impossible");
                }
                requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation du miroir");
                auto prev = SDL_GetTicksNS();
                unsigned n = 0;
                while (n < rows.size() && active()) {
                    draw.budget.resetHistory();
                    pilot.route(22. + (10 + n) / 60.);
                    if (!frame(true, {}, false, prev))
                        break;
                    auto now = SDL_GetTicksNS();
                    if (draw.renderPercent() != 100 || draw.reflectionPercent() != 100)
                        throw std::runtime_error("Échelle de comparaison des reflets invalide");
                    rows[n++] = {double(now - prev) * 1.e-6, draw.budget.lastMs, lastCosts,
                                 draw.tiles.nearUpdated, draw.mirrorRows};
                    prev = now;
                }
                if (n == rows.size())
                    break;
            }
            for (unsigned n = 0; n < rows.size(); ++n) {
                const auto &r = rows[n];
                csv << pass << ',' << draw.mirrorSamples() << ',' << n << ",100,100," << r.ms << ',' << r.work
                    << ',' << r.costs.record << ',' << r.costs.wait << ',' << r.costs.acquire << ',' << r.near
                    << ',' << mode << ',' << r.lines << '\n';
            }
            if (pass < 2 && !frame(true, "captures/" + id + "-miroir-" + mode + ".png"))
                throw std::runtime_error("Capture comparative indisponible");
        }
        draw.referenceReflection(false);
        draw.taa = false;
        pilot.selectCamera(1);
        draw.budget = saved;
        if (!csv.flush())
            throw std::runtime_error("Écriture du contrôle du miroir impossible");
    }

    // Same 42 moving FPV poses and times, old and adaptive resolve.
    // These readbacks are entirely outside the measured camera runs.
    enum class StabilityPass { Flight, Arc, Storefront };
    void checkFlightStability(const std::string &id, const auto &active,
                              StabilityPass pass = StabilityPass::Flight) {
        const auto saved = draw.budget;
        const bool gallery = pass == StabilityPass::Storefront, arc = pass == StabilityPass::Arc;
        pilot.selectCamera(1);
        pilot.lighting = 1;
        pilot.weather = 0;
        const double start = pilot.alpine() ? 7. : pilot.rivoli() ? 14.65 : pilot.f.paris ? 22.2 : 26.3;
        const char *prefix = gallery ? "runs/galerie-stabilite-" : arc ? "runs/relief-stabilite-" : "runs/stabilite-";
        std::ofstream out(prefix + id + ".csv");
        out << "filter,frame,seconds,zone,samples,mean_travel_px,mean_abs_second_delta,second_delta_over_16,"
               "mean_gradient\n";
        out << std::setprecision(10);
        std::array<stability::Frame, 3> frames;
        auto pose = [&](double t) {
            pilot.route(t);
            if (gallery) {
                // Fixed heading, slide parallel to the glass at eye level.
                // The ordinary flight sees mainly the higher ironwork here.
                const F axis(Rivoli::axis), inward(Rivoli::side);
                const float along = 36.f + 2.4f * float(t - start - 20.5 / 60.);
                pilot.eye = F(Rivoli::origin) + along * axis - .94f * inward - 1.12f * U;
                pilot.dir = glm::normalize(3.f * axis + 2.5f * inward + .07f * U);
                pilot.vertical = U;
                pilot.fov = 60.f;
            } else if (arc) {
                // Translate parallel to the Departure of the Volunteers.
                // Exactly the same poses in both filters, no camera tracking.
                const F axis(.89985f, 0, .43620f), across(.43620f, 0, -.89985f);
                pilot.eye = F(392.22f, 44.65f, -1881.311f) + 27.f * axis +
                            (15.3f + 6.f * float(t - start - 20.5 / 60.)) * across;
                pilot.dir = -axis;
                pilot.vertical = U;
                pilot.fov = 49.f;
            } else if (pilot.alpine()) {
                // Translating orbit past the chalet, aiming at the timber facade.
                pilot.eye = F(8.f, 4.f, -72.f) + float(t - 7.35) * F(5.f, .65f, -3.f);
                pilot.dir = glm::normalize(F(27, 5, -87) - pilot.eye);
                pilot.vertical = glm::normalize(U - pilot.dir * glm::dot(U, pilot.dir));
                pilot.fov = 57.f;
            }
        };
        for (bool adaptive : {false, true}) {
            draw.budget.resetHistory();
            draw.adaptiveDetail = adaptive;
            draw.taa = false;
            pose(start - 9. / 60.);
            if (!frame(true))
                throw std::runtime_error("Initialisation de la passe en vol impossible");
            draw.taa = true;
            for (int i = -8; i < 42; ++i) {
                while (!active())
                    SDL_Delay(80);
                double t = start + i / 60.;
                pose(t);
                auto &cur = frames[(i + 9) % 3];
                if (!frame(true, {}, false, 0, nullptr, nullptr, i < 0 ? nullptr : &cur))
                    throw std::runtime_error("Contrôle de la vue en vol impossible");
                if (i < 2)
                    continue;
                auto measure = [&](const char *zone, int x, int y, int r, int b) {
                    const auto m =
                        stability::compare(frames[(i + 1) % 3], frames[(i + 2) % 3], cur, x, y, r, b);
                    const double count = std::max(1u, m.samples);
                    out << (adaptive ? "adaptive" : "reference") << ',' << i - 1 << ',' << t - 1. / 60. << ','
                        << zone << ',' << m.samples << ',' << m.travel / count << ',' << m.residual / count
                        << ',' << m.tails << ',' << m.detail / count << '\n';
                };
                measure("view", 32, 32, 1888, 1168);
                if (gallery) {
                    measure("glass", 352, 166, 1792, 790);
                    measure("threshold", 400, 790, 1792, 1140);
                } else if (pilot.rivoli())
                    measure("arcades", 960, 170, 1840, 840);
            }
        }
        draw.budget = saved;
        draw.taa = false;
        if (!out.flush())
            throw std::runtime_error("Écriture du contrôle en vol impossible");
    }

    // Sample all four views over the same five seconds of flight. Keep the
    // switch, warm-up, screenshots and measurements out of the FPV results.
    bool timedFrame(Uint64 prev, FrameTrace *trace) {
        markFrame(trace, FrameTrace::Route);
        if (!frame(true, {}, false, prev, nullptr, nullptr, nullptr, trace))
            return false;
        if (trace)
            trace->end(draw.mirrorRows, draw.tiles.nearUpdated);
        return true;
    }

    void checkCameras(const std::string &id, bool withTaa, const auto &active, std::ostream &details) {
        const auto budget = draw.budget;
        const double t = pilot.alpine() ? 6. : pilot.rivoli() ? 10. : pilot.f.paris ? 22. : 8.;
        pilot.lighting = 1;
        pilot.weather = 0;
        draw.taa = withTaa;
        std::ofstream out("runs/cameras-" + id + ".csv");
        out << std::setprecision(10) << "camera,frame,ms,work_ms,scale_pct,quality,reflection_pct\n";
        std::ofstream trace("runs/couts-camera-" + id + ".csv");
        trace << "camera,frame,record_ms,wait_ms,acquire_ms,near_updated,mirror_samples,mirror_rows\n"
              << std::setprecision(10);
        struct Sample {
            double ms, work;
            int scale, quality, reflection;
            Timings costs;
            bool near;
            int lines;
        };
        constexpr const char *names[]{"poursuite", "fpv", "cinema", "verticale"};
        std::vector<FrameTrace> spans(300);
        for (int view : {1, 0, 2, LaunchSettings::topDown}) {
            const char *name = names[view];
            std::array<Sample, 300> samples;
            for (;;) {
                while (!active())
                    SDL_Delay(80);
                pilot.route(t);
                pilot.selectCamera(view);
                for (int i = 0; i < 10; ++i) {
                    pilot.route(t + i / 60.);
                    if (!frame(true))
                        throw std::runtime_error("Préparation de la caméra indisponible");
                }
                requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation des caméras");
                draw.budget.resetHistory();
                Uint64 prev = SDL_GetTicksNS();
                size_t i = 0;
                while (i < samples.size()) {
                    spans[i].begin();
                    if (!active())
                        break;
                    spans[i].mark(FrameTrace::Events);
                    pilot.route(t + (i + 10) / 60.);
                    const int quality = draw.budget.level;
                    if (!timedFrame(prev, &spans[i]))
                        break;
                    Uint64 now = SDL_GetTicksNS();
                    samples[i++] = {(now - prev) * 1.e-6,     draw.budget.lastMs,
                                    draw.renderPercent(),     quality,
                                    draw.reflectionPercent(), lastCosts,
                                    draw.tiles.nearUpdated,   draw.mirrorRows};
                    prev = now;
                }
                if (i == samples.size())
                    break;
            }
            if (pilot.viewId() != (view == LaunchSettings::topDown ? 4 : view) ||
                ((view == 0 || view == 2) && !pilot.external()) ||
                !frame(true, "captures/" + id + "-" + name + ".png", true))
                throw std::runtime_error("Caméra de contrôle indisponible");
            for (size_t i = 0; i < samples.size(); ++i) {
                const auto &s = samples[i];
                spans[i].write(details, name, i);
                trace << name << ',' << i << ',' << s.costs.record << ',' << s.costs.wait << ','
                      << s.costs.acquire << ',' << s.near << ',' << draw.mirrorSamples() << ',' << s.lines
                      << '\n';
            }
            for (size_t i = 0; i < samples.size(); ++i)
                out << name << ',' << i << ',' << samples[i].ms << ',' << samples[i].work << ','
                    << samples[i].scale << ',' << samples[i].quality << ',' << samples[i].reflection << '\n';
        }
        pilot.selectCamera(1);
        // Exercise the fallback even on a fast device. This fixed-pose check
        // is deliberately outside both the timed lap and the camera CSV.
        pilot.route(t);
        draw.budget.resetHistory();
        for (int stage : {1, 2, 0}) {
            draw.budget.resolution.stage = stage;
            const auto suffix = stage == 1 ? "-reflet90" : stage == 2 ? "-scene90" : "-scene100";
            if (!frame(true) || !frame(true, "captures/" + id + suffix + ".png", true) ||
                draw.renderPercent() != (stage == 2 ? 90 : 100) ||
                draw.reflectionPercent() != (stage ? 90 : 100))
                throw std::runtime_error("Contrôle des résolutions indisponible");
        }
        draw.budget = budget;
        draw.taa = false;
        if (!out.flush() || !trace.flush())
            throw std::runtime_error("Écriture des mesures des caméras impossible");
    }

    void inspectStreets(street::Pass pass, const std::string &path, auto active) {
        const auto budget = draw.budget;
        const bool taa = draw.taa;
        draw.taa = false;
        draw.budget.resetHistory();
        draw.budget.level = 2;
        pilot.selectCamera(1);
        pilot.lighting = 1;
        const auto inspect = [&](const street::View &view, bool corridor) {
            if (view.pass != pass)
                return;
            pilot.weather = view.weather;
            pilot.route(view.start);
            for (int i = -8; i < view.frames; ++i) {
                while (!active())
                    SDL_Delay(80);
                const auto start = SDL_GetTicksNS();
                const int n = max(0, i);
                pilot.f.flying = view.start + n / 60.;
                pilot.eye = view.camera(n);
                pilot.dir = glm::normalize(view.target - pilot.eye);
                pilot.vertical = U;
                pilot.fov = view.fov;
                // This is an observation camera. Keep the aircraft away so a
                // reaction to the rotor does not interrupt the gesture.
                pilot.f.a.p = V(pilot.eye) + 35. * up;
                pilot.f.a.v = V(0);
                std::string file;
                if (i == view.capture)
                    file = path + "-" + view.name + ".png";
                if (corridor && i == view.drink)
                    file = path + "-" + view.name + "-suite.png";
                else if (i >= 0 && (i == view.approach || i == view.drink))
                    file = path + "-" + view.name + (i == view.approach ? "-arrivee.png" : "-cafe.png");
                if (!frame(true, file))
                    throw std::runtime_error("Vue de la rue indisponible");
                if (auto ns = Budget::delay(start, SDL_GetTicksNS()))
                    SDL_DelayPrecise(ns);
            }
        };
        for (const auto &view : street::views)
            inspect(view, false);
        const auto &corridor = roadTraffic(pass != street::Pass::Perth).linked();
        if (corridor.peak()) {
            double offset = pilot.f.streetOffset;
            pilot.f.streetOffset = 0.;
            for (const auto &view : street::corridors)
                inspect(view, true);
            pilot.f.streetOffset = offset;
        }
        draw.taa = taa;
        draw.budget = budget;
    }

    void benchmark() {
        const bool paris = pilot.f.paris, alpine = pilot.alpine(), perth = !paris && !alpine;
        const char *route = alpine ? "alpine-" : perth ? "perth-" : pilot.rivoli() ? "rivoli-" : "paris-";
        std::string id = std::string("sdlgpu-") + route + stamp();
        if (draw.samples != SDL_GPU_SAMPLECOUNT_4)
            throw std::runtime_error("MSAA 4× indisponible");
        std::vector<double> times;
        times.reserve(8000);
        struct Sample {
            double work;
            int tier;
            F2 sky;
            Renderer::TileStats tiles;
            Timings costs;
            int scale, reflection;
            unsigned cars, vans, festive, walkers, birds, boats;
        };
        std::vector<Sample> samples;
        samples.reserve(2000);
        std::vector<FrameTrace> spans;
        if (draw.medium)
            spans.reserve(2000);
        auto active = [&] {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                    (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                    throw std::runtime_error("Test annulé, aucun rapport incomplet enregistré");
            }
            return SDL_GetKeyboardFocus() == d.window &&
                   !(SDL_GetWindowFlags(d.window) & SDL_WINDOW_MINIMIZED);
        };
        auto warm = [&](double t, const std::string &file = {}, bool hud = false) {
            pilot.route(t);
            if (!frame(true, file, hud))
                throw std::runtime_error("Surface de mesure indisponible");
        };
        const bool withTaa = draw.taa;
        uint64_t beforeTemporal = 0;
        // Fixed weather on the two reference shots, independently of the timed forecast.
        pilot.weather = pilot.rivoli() || perth ? 1 : 2;
        warm(pilot.rivoli() ? 12. : 5., "captures/" + id + "-meteo.png", true);
        pilot.weather = 0;
        warm(pilot.rivoli() ? 7. : 24., "captures/" + id + ".png");
        pilot.weather = draw.medium ? 3 : 0;
        for (;;) {
            while (!active())
                SDL_Delay(80);
            for (double t : {0., 7., 16., 24.})
                warm(t);
            if (perth)
                warm(28.);
            warm(0.);
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin de la chauffe");
            draw.budget.resetHistory();
            times.clear();
            samples.clear();
            spans.clear();
            beforeTemporal = draw.temporalCount();
            Uint64 start = SDL_GetTicksNS(), prev = start;
            while (prev - start < 30000000000ull) {
                auto *span = draw.medium ? &spans.emplace_back() : nullptr;
                if (span)
                    span->begin();
                if (!active())
                    break;
                markFrame(span, FrameTrace::Events);
                pilot.route(double(prev - start) * 1.e-9);
                int tier = draw.budget.level;
                if (!timedFrame(prev, span))
                    break;
                if (draw.medium) {
                    const auto activity = draw.activity();
                    samples.push_back({draw.budget.lastMs, tier, draw.climate, draw.tiles, lastCosts,
                                       draw.renderPercent(), draw.reflectionPercent(), activity.cars,
                                       activity.vans, activity.festive, activity.walkers, activity.birds,
                                       activity.boats});
                }
                auto now = SDL_GetTicksNS();
                times.push_back(double(now - prev) * 1.e-6);
                prev = now;
            }
            // Account for work still in flight at the end of the sequence.
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin du trajet");
            if (prev - start >= 30000000000ull) {
                times.back() += double(SDL_GetTicksNS() - prev) * 1.e-6;
                break;
            }
        }
        // Isolate a matched pair from a moving camera trajectory after the
        // final interval. Reset history, even when timing with TAA enabled.
        const auto count = draw.temporalCount() - beforeTemporal;
        pilot.weather = 0;
        draw.taa = false;
        const double pose = pilot.rivoli() ? 11. : 23.;
        const std::string path = "captures/" + id;
        warm(pose, path + "-brut.png");
        draw.taa = true;
        const auto sampled = draw.temporalCount();
        for (int i = 8; i >= 0; --i)
            warm(pose - i / 60., i == 0 ? path + "-taa.png" : std::string{});
        draw.taa = false;
        const auto temporalSample = draw.temporalCount() - sampled;
        if (temporalSample != 8)
            throw std::runtime_error("Historique temporel incomplet");
        if (draw.medium) {
            // Reference views are outside the timed interval. For the two new
            // maps include a close pass at water level and a landmark at dusk.
            auto detail = [&](F eye, F target, float fov, const std::string &name, double seconds = 0.) {
                pilot.route(seconds);
                pilot.eye = eye;
                pilot.dir = glm::normalize(target - eye);
                pilot.vertical = F(0, 1, 0);
                pilot.fov = fov;
                if (!frame(true, path + name + ".png"))
                    throw std::runtime_error("Capture de détail indisponible");
            };
            // Same street time and viewpoint for both captures. Keep the
            // high reference pass and the nearby fly-by outside timing.
            auto pedestrians = [&](F eye, F target, float fov, double seconds) {
                pilot.route(seconds);
                pilot.eye = eye;
                pilot.dir = glm::normalize(target-eye);
                pilot.vertical = F(0,1,0);
                pilot.fov = fov;
                auto &aircraft = pilot.f.a;
                const auto saved = aircraft;
                for (bool nearby : {false,true}) {
                    aircraft.p = V(target) + (nearby ? 1.65 : 35.) * up + V(.85,0,0);
                    aircraft.v = nearby ? V(0,0,10) : V(0,0,0);
                    if (!frame(true, path + (nearby ? "-survol.png" : "-passants.png")))
                        throw std::runtime_error("Capture des passants indisponible");
                }
                aircraft = saved;
            };
            pilot.lighting = 2;
            pilot.weather = 1;
            warm(pilot.rivoli() ? 17.45 : 23., path + "-bleu.png");
            if (perth)
                warm(27.5, path + "-rue.png");
            pilot.lighting = 1;
            pilot.weather = 0;
            if (perth) {
                pedestrians({69.8f, 7.35f, -84.15f}, {74.2f, 6.96f, -85.f}, 47.f, 12.5);
                detail({-12, 6, 8}, {20, 2, -26}, 51.f, "-vie");
                detail({5, 6, -113}, {18, 4, -123}, 58.f, "-quai");
                detail({119, 4.12, -82.8}, {121.7, 3.5, -88}, 56.f, "-pont", 1.35);
                detail({119, 4.12, -82.8}, {121.7, 3.5, -88}, 56.f, "-pont-suite", 3.1);
                // Look along the closest active lane in each outlying district.
                // Sample after timing so a teleport cannot inflate route costs.
                for (size_t site = 1; site < perthSites.size(); ++site) {
                    F origin(perthSites[site].probe);
                    origin.y = 0;
                    ParisTraffic::Pose nearest{};
                    float best = 400.f * 400.f;
                    perthTraffic().visit(origin, 0., 400.f, [&](const auto &car, float d2) {
                        if (!car.parked && d2 < best) {
                            nearest = car;
                            best = d2;
                        }
                    });
                    if (best < 400.f * 400.f) {
                        const F eye = nearest.position - nearest.axis * 12.f + F(0, 7, 0);
                        detail(eye, nearest.position + nearest.axis * 4.f, 63.f,
                               "-quartier-" + std::to_string(site + 1));
                    }
                }
            } else if (alpine) {
                detail({-13, 2.4, -47}, {-19, .45, -54}, 46.f, "-vie");
                warm(1., path + "-anneau.png");
            } else {
                // Pedestrian controls at eye level, outside the measured interval.
                if (pilot.rivoli())
                    pedestrians({2810.78f, 7.76f, -901.18f}, {2807.5f, 7.4f, -902.75f}, 45.f, 2.25);
                else
                    pedestrians({3323.3f, 8.44f, -489.2f}, {3328.f, 7.98f, -488.05f}, 46.f, 25.375);
                warm(pilot.rivoli() ? 18.4 : 11., path + "-vie.png");
            }
            if (pilot.rivoli()) {
                // Both views are outside the measured route. The side view
                // looks straight into the eastern end of the Meurice arcade.
                const F front(2896.1f, 8.64f, -855.6046f);
                const F west(Rivoli::axis), inward(Rivoli::side);
                detail(front - 5.2f * west - .4f * inward, front + 1.6f * west + 2.43f * inward,
                       58.f, "-galerie", 15.);
                // Hold the camera still while time and temporal history advance.
                // Keep moving actors out of the upper facade comparison.
                pilot.route(15.);
                const F eye = pilot.eye, dir = pilot.dir, vertical = pilot.vertical;
                draw.taa = true;
                for (int i = 0; i < 16; ++i) {
                    pilot.route(15. + i / 60.);
                    pilot.eye = eye;
                    pilot.dir = dir;
                    pilot.vertical = vertical;
                    const auto shot = i < 8 ? std::string{} : path + "-angle-" + std::to_string(i - 8) + ".png";
                    if (!frame(true, shot))
                        throw std::runtime_error("Contrôle des arcades indisponible");
                }
                draw.taa = false;
            }
            // Phase 6. No TAA history and no samples in the timed series.
            if (perth || pilot.rivoli()) {
                const auto &table = (perth ? cafe::quay : cafe::rivoli)[1];
                F eye = table.center + (perth ? -3.85f : 3.85f) * table.basis()[0] + 1.46f * U +
                        1.25f * table.axis;
                detail(eye, table.center + 1.14f * U, 46.f, "-terrasse", 1.35);
                detail(eye, table.center + 1.14f * U, 46.f, "-terrasse-suite", 3.1);
                const auto &roads = roadTraffic(paris);
                const traffic::Site *nearest = nullptr;
                float distance = 1.e6f;
                for (auto &s : roads.junctions()) {
                    float d = glm::distance(s.start, table.center);
                    if (s.rule == traffic::Rule::Zebra && d < distance) {
                        nearest = &s;
                        distance = d;
                    }
                }
                if (nearest) {
                    const auto &s = *nearest;
                    F middle = s.point(.5f);
                    F look = middle + 1.1f * U;
                    // On the quay the verge is tree-lined. Look along the
                    // centre of the road from below the canopy.
                    F watch = perth ? middle + 3.45f * U + 5.25f * s.a.forward
                                    : s.start + 4.7f * U + 8.5f * s.a.forward;
                    double empty = s.crossingStart + (s.emptySlot() + 4) * traffic::period;
                    detail(watch, look, 58.f, "-passage-libre", empty + .5 * s.duration);
                    detail(watch, look, 58.f, "-priorite", empty + traffic::period + .5 * s.duration);
                }
                if (pilot.rivoli()) {
                    constexpr double time = 7.;
                    F rider = cycles::ground(14, 1);
                    float best = 1.e6f;
                    cycles::visit(rider, time, 35.f, [&](F p, F, F, double, unsigned) {
                        float d = glm::distance(p, table.center);
                        if (d < best) {
                            rider = p;
                            best = d;
                        }
                    });
                    detail(rider + 3.f * cycles::side + 1.6f * cycles::axis + 1.02f * U,
                           rider + .91f * U, 43.f, "-cycliste", time);
                }
            } else if (alpine) {
                // Three identical camera and time samples on the same blades.
                pilot.route(0.);
                F lawn(29.796f, 8.813f, -136.976f);
                pilot.eye = lawn + F(.28, .53, .87);
                pilot.dir = glm::normalize(lawn + .09f * U - pilot.eye);
                pilot.vertical = U;
                pilot.fov = 39.f;
                auto &f = pilot.f;
                const auto saved = f.a;
                const auto env = f.env;
                const auto wind = f.wind;
                f.a.p = V(lawn) + .76 * up;
                f.a.q = Q(1, 0, 0, 0);
                f.a.v = f.wind = V(0);
                for (int i = 0; i < 3; ++i) {
                    f.a.rpm = i == 2 ? 11500. : 0.;
                    f.env.breeze = i == 1;
                    f.env.windSpeed = 3.;
                    const char *name = i == 0 ? "-herbe" : i == 1 ? "-vent" : "-souffle";
                    if (!frame(true, path + name + ".png"))
                        throw std::runtime_error("Capture de végétation indisponible");
                }
                f.a = saved;
                f.env = env;
                f.wind = wind;
            }
            pilot.lighting = 2;
            pilot.weather = perth ? 0 : 2;
            if (perth)
                detail({69, 7.6, -63}, {73, 6.7, -84}, 57.f, "-noel");
            else {
                warm(pilot.rivoli() ? 12.8 : alpine ? 7.30 : 23., path + "-noel.png");
                if (alpine)
                    detail({8, 4, -72}, {27, 5, -87}, 57.f, "-chalet");
            }
            if (paris && !pilot.rivoli()) {
                // A separate snow pass at blue hour. Never add these intervals
                // to the established daylight route or its TAA counters.
                const auto daylightBudget = draw.budget;
                struct FlightSample {
                    const char *place;
                    unsigned frame, triangles;
                    int tier;
                    double interval, work;
                };
                std::vector<FlightSample> flights;
                flights.reserve(780);
                draw.taa = withTaa;
                auto flyby = [&](const char *name, F eye, F target, float fov) {
                    const F side = glm::normalize(glm::cross(target - eye, U));
                    auto poseAt = [&](float t) {
                        pilot.eye = eye + (t - 2.f) * 2.4f * side;
                        pilot.dir = glm::normalize(target - pilot.eye);
                        pilot.vertical = glm::normalize(U - pilot.dir * glm::dot(U, pilot.dir));
                        pilot.fov = fov;
                        pilot.f.flying = 21. + t;
                    };
                    // Weather, cars and pedestrians are animated throughout.
                    auto from = flights.size();
                    do {
                        while (!active())
                            SDL_Delay(80);
                        flights.resize(from);
                        poseAt(0.f);
                        for (int i = 0; i < 6; ++i)
                            if (!frame(true))
                                throw std::runtime_error("Vue de contrôle indisponible");
                        requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation de la vue de contrôle");
                        draw.budget.resetHistory();
                        Uint64 begin = SDL_GetTicksNS(), prev = begin;
                        while (prev - begin < 4000000000ull && active()) {
                            poseAt(float(double(prev - begin) * 1.e-9));
                            const int tier = draw.budget.level;
                            if (!frame(true, {}, false, prev))
                                break;
                            const Uint64 now = SDL_GetTicksNS();
                            flights.push_back({name, unsigned(flights.size() - from), draw.activity().festive,
                                               tier, double(now - prev) * 1.e-6, draw.budget.lastMs});
                            prev = now;
                        }
                        if (prev - begin >= 4000000000ull)
                            break;
                    } while (true);
                    poseAt(2.f);
                    if (!frame(true, path + "-" + name + ".png"))
                        throw std::runtime_error("Capture de contrôle indisponible");
                };
                auto writeFlights = [&](const char *prefix) {
                    std::ofstream extra("runs/" + std::string(prefix) + id + ".csv");
                    extra << "site,frame,ms,work_ms,quality,holiday_triangles\n" << std::setprecision(12);
                    for (auto s : flights)
                        extra << s.place << ',' << s.frame << ',' << s.interval << ',' << s.work << ','
                              << s.tier << ',' << s.triangles << '\n';
                    if (!extra.flush())
                        throw std::runtime_error("Écriture des vols de contrôle impossible");
                    flights.clear();
                };
                flyby("montmartre", {3926, 105, -3190}, {3927, 123, -3255}, 61.f);
                flyby("bastille", {5762, 25, 488}, {5820, 35, 463}, 65.f);
                flyby("illuminations", {3144, 12, -1381}, {3153, 13, -1401}, 72.f);
                writeFlights("noel-");
                // Match the exact path in leaf and bare, with a second
                // longer perspective for the rows along the avenue.
                pilot.lighting = 1;
                auto garden = [&](const char *name) {
                    flyby(name, {2897, 10, -805}, {2878, 10, -793}, 55.f);
                };
                garden("tuileries-neige");
                pilot.weather = 0;
                garden("tuileries");
                flyby("champs", {535, 35, -1815}, {392, 45, -1881}, 56.f);
                writeFlights("arbres-");
                // A separate trace at sculpture height on each side. Do not
                // mix these samples with the avenue or the Seine benchmark.
                const F arc(392.22f, 44.65f, -1881.311f);
                const F axis(.89985f, 0, .43620f), across(.43620f, 0, -.89985f);
                for (float face : {1.f, -1.f}) {
                    F pier = arc + face * 15.3f * across;
                    flyby(face > 0 ? "arc-champs" : "arc-grande-armee", pier + face * 29.f * axis,
                          pier + face * 12.f * axis, 49.f);
                }
                writeFlights("relief-");
                draw.taa = false;
                draw.budget = daylightBudget;
            }
            if (!pilot.rivoli())
                checkWater(id, withTaa, active);
            {
                std::ofstream details("runs/etapes-" + id + ".csv");
                FrameTrace::header(details);
                for (size_t i = 0; i < samples.size(); ++i)
                    spans.at(i).write(details, "vol", i);
                checkCameras(id, withTaa, active, details);
                if (!details.flush())
                    throw std::runtime_error("Écriture des étapes de rendu impossible");
            }
            checkFlightStability(id, active);
            if (pilot.rivoli())
                checkFlightStability(id, active, StabilityPass::Storefront);
            if (paris && !pilot.rivoli())
                checkMirrorCost(id, active);
            // Survey references after ALL timed sequences. Moving to the
            // Arc or the Madeleine replaces the resident streaming window.
            if (paris) {
                pilot.selectCamera(1);
                pilot.weather = 0;
                pilot.lighting = 1;
                draw.taa = false;
                if (pilot.rivoli()) {
                    const F front(2896.1f, 8.64f, -855.6046f);
                    const F west(Rivoli::axis), inward(Rivoli::side);
                    auto point = [&](float station, float depth, float y) {
                        return front + station * west + depth * inward + (y - front.y) * U;
                    };
                    detail(point(1, -4.7f, 15.55f), point(7.5f, -.3f, 15.65f), 49.f, "-balcons", 15.);
                    detail(point(1.7f, 1.47f, 8.33f), point(4.44f, 3.78f, 8.5f), 65.f, "-vitrines", 15.);
                    detail(point(13, -7, 31.7f), point(7, 4, 28.7f), 43.f, "-mansarde", 15.);
                    detail({2890, 35, -865}, {2885, 31, -875}, 45.f, "-cheminees", 15.);
                    detail({2892, 36, -873}, {2876, 30, -878}, 46.f, "-toits", 15.);
                    detail({3055.13f, 35.34f, -807.37f}, {3051.28f, 30.85f, -805.99f}, 49.f,
                           "-tuiles", 15.);
                } else {
                    const F centre(392.22f, 60.5f, -1881.311f);
                    const F axis(.89985f, 0, .43620f), across(.43620f, 0, -.89985f);
                    detail(centre - 23.f * axis + 3.f * across, centre - 11.1f * axis + 7.f * across,
                           49.f, "-renommee");
                    detail(centre + 57.f * axis - 7.f * U, centre - 3.f * U, 58.f, "-arc");
                    detail(centre - 57.f * axis - 7.f * U, centre - 3.f * U, 58.f, "-arc-revers");
                    detail(centre + 23.f * axis - 3.f * across, centre + 11.1f * axis - 7.f * across,
                           49.f, "-renommee-est");
                    for (float face : {1.f, -1.f}) {
                        auto pier = [&](float side, const char *name) {
                            detail(centre + face * (29.f * axis + 19.f * side * across) - 15.5f * U,
                                   centre + face * (12.f * axis + 15.3f * side * across) - 15.65f * U,
                                   49.f, name);
                        };
                        pier(-1.f, face > 0 ? "-triomphe" : "-paix");
                        pier(1.f, face > 0 ? "-volontaires" : "-resistance");
                    }
                    detail(centre + 26.f * axis + 19.f * across + 6.f * U,
                           centre + 11.1f * axis + 15.1f * across + 3.f * U, 49.f, "-frise");
                    detail(centre - 22.f * axis - 9.f * across + 5.4f * U,
                           centre - 11.7f * axis + 2.8f * across + 7.7f * U, 35.f, "-corniche");
                    detail(centre - 19.f * axis + 4.f * across - 16.f * U,
                           centre - 12.f * axis + 15.3f * across - 15.6f * U, 61.f, "-arc-profil");
                    detail(centre + 3.f * axis - 15.f * U, centre + 15.f * axis - 4.f * U,
                           78.f, "-voute");
                    detail(centre + 303.f * axis - 3.f * U, centre - 3.f * U, 14.f, "-arc-loin");
                    const F pad(perthMap(true).below(parisSites[19].probe, 400.).point);
                    detail(pad + 2.f * U, centre - 10.f * U, 82.f, "-arc-depart");
                    pilot.lighting = 2;
                    detail(centre - 62.f * axis + 16.f * across - 15.f * U,
                           centre - 4.f * U, 58.f, "-arc-nuit");
                    pilot.lighting = 1;
                    checkFlightStability(id, active, StabilityPass::Arc);
                    detail({2521.4f, 40.f, -1387.8f}, {2524.8f, 41.3f, -1400.5f}, 42.f, "-madeleine");
                }
            }
            if (!alpine && pilot.traffic && d.window)
                inspectStreets(perth            ? street::Pass::Perth
                               : pilot.rivoli() ? street::Pass::Rivoli
                                                : street::Pass::Seine,
                               path, active);
        }
        // The guide is hidden on automated camera routes. Capture its actual
        // projections after the last timed interval, before the final device check.
        if (draw.medium && paris && !pilot.rivoli()) {
            auto guideShot = [&](const char *name) {
                draw.taa = false;
                for (int i = 0; i < 5; ++i) {
                    if (!frame(true))
                        throw std::runtime_error("Surface de contrôle indisponible");
                    draw.taa = withTaa;
                }
                if (!frame(true, "captures/" + id + "-guide-" + name + ".png", true))
                    throw std::runtime_error("Capture du guide indisponible");
            };
            inspectIena(pilot, guideShot);
            // A missed start illustrates the debrief on the actual scene.
            // Non-interactive trials never load or save a player's records.
            pilot.startTrial(trialAt(0, 0));
            pilot.advanceTrial({0., 0., 0., -.75}, 480 * 3);
            guideShot("bilan");
        }
        d.verify(true);
        std::vector<double> sorted = times;
        std::sort(sorted.begin(), sorted.end());
        auto tail = (times.size() + 99) / 100;
        double total = std::accumulate(times.begin(), times.end(), 0.);
        double slow = std::accumulate(sorted.end() - tail, sorted.end(), 0.);
        std::string out = "runs/" + id;
        std::ofstream csv(out + ".csv");
        csv << std::setprecision(12) << "frame,ms";
        if (draw.medium)
            csv << ",work_ms,quality,rain,snow,tiles_uploaded,tiles_reused,tiles_staged"
                   ",record_ms,wait_ms,acquire_ms,scale_pct,reflection_pct,blocks_direct,blocks_staged"
                   ",shadow_staged,shadow_reused,cars_near,vans_near,holiday_triangles";
        if (draw.medium && !paris)
            csv << ",walkers,birds,boats";
        csv << '\n';
        for (size_t i = 0; i < times.size(); ++i) {
            csv << i << ',' << times[i];
            if (draw.medium) {
                const auto &s = samples.at(i);
                csv << ',' << s.work << ',' << s.tier << ',' << s.sky.x << ',' << s.sky.y << ','
                    << s.tiles.uploaded << ',' << s.tiles.reused << ',' << s.tiles.staged << ','
                    << s.costs.record << ',' << s.costs.wait << ',' << s.costs.acquire << ',' << s.scale << ','
                    << s.reflection << ',' << s.tiles.directBlocks << ',' << s.tiles.stagedBlocks << ','
                    << s.tiles.shadowStaged << ',' << s.tiles.shadowReused << ',' << s.cars << ','
                    << s.vans << ',' << s.festive;
                if (!paris)
                    csv << ',' << s.walkers << ',' << s.birds << ',' << s.boats;
            }
            csv << '\n';
        }
        std::ofstream report(out + ".txt");
        report
            << std::fixed << std::setprecision(5) << "IKAROS = " << version
            << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
            << "\nVideo driver = " << d.video
            << "\nWindow = 1920 x 1200\nInternal = 1920 x 1200\nReflection = 1920 x 1200\nMSAA = 4\n"
               "Lighting = 1\nMaterials = GGX\nIndirect = IKB1\nNear shadow = 1536 / 96 m + moving casters\nNear updates = "
            << std::count_if(samples.begin(), samples.end(), [](const auto &s) { return s.tiles.nearUpdated; })
            << "\nLocal light zones = " << draw.localZones() << "\nLocal light bytes = " << draw.localBytes()
            << "\nLocal light preparation ms = " << draw.localStartupMs()
            << "\nLocal light eligible frames (all views) = " << draw.localFrames()
            << "\nWeather = "
            << (draw.medium ? "variable" : "clear") << "\nTemporal AA = " << (withTaa ? "on" : "off")
            << "\nTemporal frames = " << count
            << "\nSwap interval = 0\nPresent = immediate\n"
               "Tree culling = compute\nWeather simulation = compute\nOcclusion = depth\nTemporal sample = "
            << temporalSample << "\nTiming = CPU frame intervals, final queue drained\nMap = "
            << (alpine           ? "Lac alpin (IKL1)"
                : perth          ? "Perth / Elizabeth Quay (IKQ1)"
                : pilot.rivoli() ? "Paris / Rivoli (IKF1)"
                                 : "Paris / Seine (IKP2)")
            << "\nFrames = " << times.size() << "\nMean FPS = " << 1000. * times.size() / total
            << "\n1% low FPS = " << 1000. * tail / slow
            << "\np99 ms = " << sorted[size_t(.99 * (times.size() - 1))] << "\nWorst ms = " << sorted.back()
            << "\n";
        if (paris)
            report << "Facade format = " << (draw.compressedFacades() ? "BC7" : "RGBA8")
                   << "\nDetail format = RGBA8\nCached blocks = " << draw.cachedBlocks()
                   << "\nReordered blocks = " << draw.reorderedBlocks()
                   << "\nRivoli material bytes = " << draw.galleryBytes() << "\n";
        if (!alpine) {
            const auto &roads = roadTraffic(paris);
            const auto &plan = roads.linked();
            report << "SUMO approaches = " << roads.sumoApproaches() << "\n"
                   << "SUMO corridor = " << (plan.active() ? plan.peak() ? "peak" : "calm" : "local") << "\n"
                   << "SUMO corridor cars = " << plan.drivers() << "\n"
                   << "SUMO corridor lap s = " << plan.duration() << "\n";
        }
        if (draw.medium) {
            auto audit = draw.surfaceAudit();
            report << "Reflection samples = " << draw.mirrorSamples() << "\nAdaptive TAA = on\n"
                   << "Surface triangles checked = " << audit.checked
                   << "\nSurface duplicates = " << audit.duplicates
                   << "\nSurface conflicts = " << audit.conflicts << "\n"
                   << (alpine ? "Terrain list hits = " : "Dual decoder frames = ") << draw.parallelFrames()
                   << "\n";
            if (alpine)
                report << "Terrain forecasts = " << draw.terrainRequests() << "\n";
            int scale = 100, reflection = 100, resets = 0, previous = 100;
            for (const auto &sample : samples) {
                scale = std::min(scale, sample.scale);
                reflection = std::min(reflection, sample.reflection);
                resets += sample.scale != previous;
                previous = sample.scale;
            }
            report << "Render scale min = " << scale << "\nReflection scale min = " << reflection
                   << "\nResolution resets = " << resets << "\n";
            report << "Profile = medium\nFrame cap = 60\nOptimizations = adaptive\nCamera frames = 300\n"
                   << (paris    ? "Dynamic city = on\nParis activity = winter\n"
                       : alpine ? "Dynamic scene = on\nScene activity = alpine\n"
                                : "Dynamic scene = on\nScene activity = quay\n")
                   << "Adaptive changes = " << draw.budget.changes
                   << "\nQuality min = " << draw.budget.minimum << "\nQuality max = " << draw.budget.maximum
                   << "\n";
        }
        if (!csv.flush() || !report.flush())
            throw std::runtime_error("Écriture du rapport impossible");
        std::cout << "Rapport • " << out << ".txt" << std::endl;
    }
};
} // namespace ik::gpu

int main(int argc, char **argv) try {
    using namespace ik::gpu;
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage;
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--halles-poses") {
        est_inspection::checkPoses(version, true, est_inspection::insideTwelfth);
        return 0;
    }
    if (argc == 2 && (std::string_view(argv[1]) == "--est-poses" || std::string_view(argv[1]) == "--onze-poses" ||
                      std::string_view(argv[1]) == "--barbes-poses" ||
                      std::string_view(argv[1]) == "--ornano-poses" ||
                      std::string_view(argv[1]) == "--nord-poses" ||
                      std::string_view(argv[1]) == "--vingt-poses" || std::string_view(argv[1]) == "--douze-poses")) {
        est_inspection::checkPoses(version, true, std::string_view(argv[1]) == "--barbes-poses" ? 218 :
                                                    std::string_view(argv[1]) == "--ornano-poses" ? 118 :
                                                    std::string_view(argv[1]) == "--nord-poses" ? 18 :
                                                    std::string_view(argv[1]) == "--vingt-poses" ? 20 :
                                                    std::string_view(argv[1]) == "--douze-poses" ? 12 :
                                                   std::string_view(argv[1]) == "--onze-poses" ? 11 : 0);
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--seine-poses") {
        seine_pass::checkPoses();
#ifdef IKAROS_SEINE_FILM
        seine_film::check();
#endif
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--paris061-poses") {
        facades_061::checkPoses();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--paris060-poses") {
        facades_060::checkPoses();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--paris059-poses") {
        facades_059::checkPoses();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--paris058-poses") {
        facades_058::checkPoses();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--facades-poses") {
        facades_inspection::checkPoses();
        return 0;
    }
    Options options(argc, argv);
    if (options.paris061)
        facades_061::checkVariant(options.facadesAfter);
    if (options.paris060)
        facades_060::checkVariant(options.facadesAfter);
    if (options.paris059)
        facades_059::checkVariant(options.facadesAfter);
    if (options.paris058)
        facades_058::checkVariant(options.facadesAfter);
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("captures");
    // Only the launcher's Auto path may recover before the first frame.
    // Once airborne, a second process would silently reset the flight.
    bool starting = options.configured && options.configured->renderer == ik::LaunchSettings::automatic;
    try {
        std::vector<ik::freestyle::Sample> course;
        if (options.freestyle)
            course = ik::freestyle::Course().run();
        const auto flightId = options.freestyle ? stamp() : std::string{};
        std::optional<FlightMovie> movie;
        if (options.record)
            movie.emplace(flightId, course);
        Display d;
        const bool fullscreen = options.fullWindow || options.facades || options.mysteryTest || options.streetTest || options.trainTest || options.blueTest || options.verrieresSport || (options.longFlight && !options.offscreen) ||
                                (options.configured && options.configured->fullscreen);
        const bool loading = options.configured && !options.bench && ik::startup::active();
        if (loading)
            ik::startup::signal(ik::startup::Stage::Device);
        pipelineStats = {options.startupTest};
        facade_benchmark::FlightMemory flightMemory;
        if (options.seineTest || options.estTest)
            flightMemory.start(5000);
        else if (options.paris061 || options.paris060)
            flightMemory.start();
        startup_test::StartupMemory startupMemory;
        if (options.startupTest)
            startupMemory.start();
        const auto start = startup_test::Clock::now();
        d.init(options.bench, options.medium, fullscreen, options.offscreen, loading);
        const auto deviceReady = startup_test::Clock::now();
        if (options.paris && !options.bench && !options.demo && !options.districtTour && !options.lyonForecourt && !options.gambetta &&
            !options.lachaise && !options.joffrin && !options.clignancourt && !options.barbes && !options.charonne && !options.lastTrain &&
            !(options.configured && options.configured->streetLaunch()))
            ik::parisTraffic(SDL_GetPerformanceCounter() / 1009);
        Game game(d, options);
        if (options.cathedralMovie) {
            filmCathedrale(game, stamp(), version);
        } else if (options.estTest) {
            est_inspection::run(game, stamp(), flightMemory, version, options.districtTest);
        } else if (options.seineTest) {
            seine_pass::run(game, stamp(), options.facadesAfter, flightMemory, version);
        } else if (options.paris061) {
            facades_061::run(game, stamp(), options.facadesAfter, flightMemory);
        } else if (options.paris060) {
            facades_060::run(game, stamp(), options.facadesAfter, flightMemory);
        } else if (options.paris059) {
            facades_059::run(game, stamp(), options.facadesAfter);
        } else if (options.paris058) {
            facades_058::run(game, stamp(), options.facadesAfter);
        } else if (options.facades) {
            facades_inspection::run(game, stamp(), options.facadesAfter);
        } else if (options.visitQuarter) {
            game.visitQuarter();
        } else if (options.freestyle) {
            auto next = options;
            next.paris = false;
            auto perth = std::make_unique<Game>(d, next);
            flyFreestyle(game, *perth, course, flightId, version, movie ? &*movie : nullptr);
        } else if (options.bridgeTest) {
            bridgeVulkan(game, version);
        } else if (options.discoveryTest) {
            discovery::render(game, version, [&](auto &active) {
                qualification::run(game, "runs/decouverte", active);
            });
        } else if (options.mysteryTest)
            mysteryBenchmark(game, stamp(), version, options.qualify);
        else if (options.streetTest)
            missionBenchmark<false, true>(game, stamp(), version);
        else if (options.trainTest)
            missionBenchmark<true>(game, stamp(), version);
        else if (options.blueTest)
            missionBenchmark<false>(game, stamp(), version);
        else if (options.makePreviews)
            previews::capture(game, stamp(), options.districtsOnly);
        else if (options.startupTest)
            startup_test::measure(game, *options.longFlight, options.warmCache, start, deviceReady, stamp(),
                                  startupMemory);
        else if (options.urbanTest)
            long_flight::urban(game, stamp(), options.groundTest, options.railTest);
        else if (options.longFlight && options.offscreen)
            long_flight::review(game, *options.longFlight, stamp());
        else if (options.longFlight)
            long_flight::benchmark(game, *options.longFlight, stamp());
        else if (options.profiles)
            profiles::compare(game, stamp(), options.comparison);
        else if (options.surveyTour)
            flySurvey(game, stamp(), version);
        else if (options.verrieresSport)
            flyVerrieres(game, stamp(), version, options.verrieresFilm, options.hallesSport, options.sentierSport, options.navigationParis, options.padCheck);
        else if (options.gares)
            flyDistrict<ik::gares_course::Course>(game, stamp(), version, false, options.balanced);
        else if (options.vivienne)
            flyDistrict<ik::vivienne_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.boulevards)
            flyDistrict<ik::boulevards_course::Course>(game, stamp(), version, options.districtTour, options.balanced);
        else if (options.galeries)
            flyDistrict<ik::galeries_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.canal)
            flyDistrict<ik::canal_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.rivedroite)
            flyDistrict<ik::rivedroite_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.marais)
            flyDistrict<ik::marais_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.chatelet)
            flyDistrict<ik::chatelet_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.monuments)
            flyDistrict<ik::monuments_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.districtBench && options.site == int(ik::rives_course::site))
            flyDistrict<ik::rives_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.districtBench && options.site == int(ik::cite_course::site))
            flyDistrict<ik::cite_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.districtBench && options.site == int(ik::coeur_course::site))
            flyDistrict<ik::coeur_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.districtBench && options.site == int(ik::pompidou_course::site))
            flyDistrict<ik::pompidou_course::Course>(game, stamp(), version, options.districtTour);
        else if (options.districtBench)
            flyDistrict<ik::halles_course::Course>(game, stamp(), version, false);
        else if (options.acroBench)
            benchmarkAcro(game, stamp(), version);
        else if (options.bench)
            game.benchmark();
        else {
            game.play(starting);
            if (options.configured && options.configured->activity != 3 &&
                !options.configured->mission() &&
                !options.configured->rememberCamera(game.pilot.cameraPreference()))
                std::cerr << "IKAROS • " << ik::tr("Impossible de mémoriser la caméra", "Could not save camera")
                          << '\n';
        }
    } catch (const std::exception &e) {
        if (!starting)
            throw;
        std::cerr << "IKAROS • Vulkan • " << e.what() << '\n';
        return ik::LaunchSettings::startupFailure;
    }
    return 0;
} catch (const std::exception &e) {
    std::cerr << "IKAROS • " << e.what() << "\n";
    return 1;
}
