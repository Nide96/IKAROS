cmake_minimum_required(VERSION 3.20)
project(Ikaros VERSION 0.73.0 LANGUAGES CXX)
include(tools/maps.cmake)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FlightDeps REQUIRED IMPORTED_TARGET sdl3>=3.2 epoxy egl freetype2 libpng libturbojpeg)
find_package(glm REQUIRED)
find_package(ZLIB REQUIRED)
link_libraries(ZLIB::ZLIB)
find_package(Threads REQUIRED)
pkg_check_modules(LocalAPI REQUIRED IMPORTED_TARGET libcurl json-c)
add_compile_options(-Wall -Wextra -Wpedantic)
include_directories(src)
enable_testing()
add_library(rcn3 STATIC src/rcn3/bridge.cpp src/rcn3/activation.cpp)
target_link_libraries(rcn3 PUBLIC PkgConfig::FlightDeps Threads::Threads)
add_executable(ikaros_rcn3 EXCLUDE_FROM_ALL src/rcn3/diagnostic.cpp)
target_link_libraries(ikaros_rcn3 PRIVATE rcn3)
add_executable(rcn3_replay EXCLUDE_FROM_ALL src/rcn3/replay.cpp)
add_executable(rcn3_test tests/rcn3.cpp)
target_link_libraries(rcn3_test PRIVATE rcn3 glm::glm PkgConfig::LocalAPI)
add_test(NAME rcn3 COMMAND rcn3_test)
set_tests_properties(rcn3 PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy" TIMEOUT 30)
foreach(test IN ITEMS activation series fpv)
    add_executable(${test}_test tests/${test}_test.cpp)
    target_link_libraries(${test}_test PRIVATE rcn3 glm::glm PkgConfig::LocalAPI)
    add_test(NAME ${test} COMMAND ${test}_test)
    set_tests_properties(${test} PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy" TIMEOUT 30)
endforeach()
add_executable(hardware_test tests/hardware.cpp)
add_test(NAME hardware COMMAND hardware_test)
add_executable(physics_test tests/physics.cpp)
target_link_libraries(physics_test PRIVATE glm::glm)
add_test(NAME flight COMMAND physics_test)
add_executable(acro_air_test tests/acro_air.cpp)
target_link_libraries(acro_air_test PRIVATE glm::glm)
add_test(NAME acro_air COMMAND acro_air_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(acro_rates_test tests/acro_rates.cpp)
target_link_libraries(acro_rates_test PRIVATE glm::glm)
add_test(NAME acro_rates COMMAND acro_rates_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(acro_drive_test tests/acro_drive.cpp)
target_link_libraries(acro_drive_test PRIVATE glm::glm)
add_test(NAME acro_drive COMMAND acro_drive_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(acro_course_test tests/acro_course.cpp)
target_link_libraries(acro_course_test PRIVATE glm::glm)
add_test(NAME acro_course COMMAND acro_course_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(freestyle_test tests/freestyle.cpp)
target_link_libraries(freestyle_test PRIVATE glm::glm)
add_test(NAME freestyle COMMAND freestyle_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(ikaros_fpv_lab EXCLUDE_FROM_ALL tools/flight20/bench.cpp)
target_link_libraries(ikaros_fpv_lab PRIVATE glm::glm)
add_executable(ikaros_rates_lab EXCLUDE_FROM_ALL tools/flight20/rates.cpp)
target_link_libraries(ikaros_rates_lab PRIVATE glm::glm)
add_executable(ikaros_drive_lab EXCLUDE_FROM_ALL tools/flight20/drive.cpp)
target_link_libraries(ikaros_drive_lab PRIVATE glm::glm)
add_executable(ikaros_deuche EXCLUDE_FROM_ALL tools/deuche_schedule.cpp)
add_executable(ikaros_storefronts EXCLUDE_FROM_ALL tools/bake_storefronts.cpp)
add_executable(ikaros_panorama EXCLUDE_FROM_ALL tools/bake_panorama.cpp)
target_link_libraries(ikaros_panorama PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
target_link_libraries(ikaros_storefronts PRIVATE PkgConfig::FlightDeps)
add_executable(ikaros_shop_probe EXCLUDE_FROM_ALL tools/storefront_probe.cpp)
target_link_libraries(ikaros_shop_probe PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
add_executable(ikaros_clearance EXCLUDE_FROM_ALL tools/traffic_clearance.cpp)
target_link_libraries(ikaros_clearance PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
target_link_libraries(ikaros_deuche PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
add_executable(ikaros src/main.cpp)
target_link_libraries(ikaros PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_executable(ikaros_challenge EXCLUDE_FROM_ALL src/challenge.cpp)
target_link_libraries(ikaros_challenge PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_executable(ikaros_tour EXCLUDE_FROM_ALL src/tour.cpp)
target_link_libraries(ikaros_tour PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_executable(input_test tests/input.cpp)
target_link_libraries(input_test PRIVATE glm::glm PkgConfig::FlightDeps)
add_test(NAME input_audio COMMAND input_test)
foreach(test IN ITEMS rc_profile rc_layout rc_flight rc_switches)
    add_executable(${test}_test tests/${test}.cpp)
    target_link_libraries(${test}_test PRIVATE glm::glm PkgConfig::FlightDeps)
    add_test(NAME ${test} COMMAND ${test}_test)
    set_tests_properties(${test} PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy" TIMEOUT 20)
endforeach()
target_link_libraries(rc_flight_test PRIVATE PkgConfig::LocalAPI Threads::Threads)
target_link_libraries(rc_switches_test PRIVATE PkgConfig::LocalAPI Threads::Threads)
add_executable(soundtrack_test tests/soundtrack.cpp)
target_link_libraries(soundtrack_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME soundtrack COMMAND soundtrack_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
set_tests_properties(soundtrack PROPERTIES ENVIRONMENT "SDL_AUDIO_DRIVER=dummy")
add_executable(ikaros_audio EXCLUDE_FROM_ALL tools/ecoute.cpp)
target_link_libraries(ikaros_audio PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_executable(xbox_test tests/xbox.cpp)
target_link_libraries(xbox_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME xbox COMMAND xbox_test "${CMAKE_BINARY_DIR}/xbox" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(acro_test tests/acro.cpp)
target_link_libraries(acro_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME acro COMMAND acro_test "${CMAKE_BINARY_DIR}/acro" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(school_test tests/school.cpp)
target_link_libraries(school_test PRIVATE glm::glm)
add_test(NAME school COMMAND school_test)
add_executable(wind_test tests/second_wind.cpp)
target_link_libraries(wind_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/second-wind")
add_test(NAME second_wind COMMAND wind_test WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/second-wind")
add_executable(alpine_test tests/alpine.cpp)
target_link_libraries(alpine_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/alpine")
add_test(NAME alpine COMMAND alpine_test WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/alpine")
add_executable(immersion_test tests/immersion.cpp)
target_link_libraries(immersion_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/immersion")
add_test(NAME immersion COMMAND immersion_test WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/immersion")
add_executable(impact_test tests/impact.cpp)
target_link_libraries(impact_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/impact")
add_test(NAME impact COMMAND impact_test "${CMAKE_BINARY_DIR}/impact" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(actor_contacts_test tests/actor_contacts.cpp)
target_link_libraries(actor_contacts_test PRIVATE glm::glm)
add_test(NAME actor_contacts COMMAND actor_contacts_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(actor_replay_test tests/actor_replay.cpp)
target_link_libraries(actor_replay_test PRIVATE glm::glm PkgConfig::LocalAPI)
add_test(NAME actor_replay COMMAND actor_replay_test "${CMAKE_BINARY_DIR}/actor-replay" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(perth_test tests/perth.cpp)
target_link_libraries(perth_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME perth COMMAND perth_test "${CMAKE_BINARY_DIR}/perth-qa" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(map_startup_test tests/map_startup.cpp)
target_link_libraries(map_startup_test PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
add_test(NAME map_startup COMMAND map_startup_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(paris_test tests/paris.cpp)
target_link_libraries(paris_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME paris COMMAND paris_test "${CMAKE_BINARY_DIR}/paris-qa" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(coeur_test tests/coeur.cpp)
target_link_libraries(coeur_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME coeur COMMAND coeur_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(cite_test tests/cite.cpp)
target_link_libraries(cite_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME cite COMMAND cite_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(rives_test tests/rives.cpp)
target_link_libraries(rives_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME rives COMMAND rives_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(reperes_test tests/reperes.cpp)
target_link_libraries(reperes_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME reperes COMMAND reperes_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(funicular_test tests/funicular.cpp)
target_link_libraries(funicular_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME funicular COMMAND funicular_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(panorama_test tests/panorama.cpp)
target_link_libraries(panorama_test PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
add_test(NAME panorama COMMAND panorama_test "${CMAKE_CURRENT_BINARY_DIR}/panorama-qa" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(monuments_test tests/monuments.cpp)
target_link_libraries(monuments_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME monuments COMMAND monuments_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(survey_test tests/survey.cpp)
target_link_libraries(survey_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME survey COMMAND survey_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(halles_test tests/halles.cpp)
target_link_libraries(halles_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME halles COMMAND halles_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(pompidou_test tests/pompidou.cpp)
target_link_libraries(pompidou_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME pompidou COMMAND pompidou_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(rivoli_test tests/rivoli.cpp)
target_link_libraries(rivoli_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME rivoli COMMAND rivoli_test "${CMAKE_BINARY_DIR}/rivoli-qa" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(trial_times_test tests/trial_times.cpp)
target_link_libraries(trial_times_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME trial_times COMMAND trial_times_test "${CMAKE_BINARY_DIR}/trials-qa" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(paris_assets_test tests/paris_assets.cpp)
target_link_libraries(paris_assets_test PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
add_test(NAME paris_assets COMMAND paris_assets_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(landing_test tests/landing.cpp)
target_link_libraries(landing_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME landing COMMAND landing_test "${CMAKE_BINARY_DIR}/landing-qa" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(metro_test tests/metro.cpp)
target_link_libraries(metro_test PRIVATE glm::glm Threads::Threads)
add_test(NAME metro COMMAND metro_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(surfaces_test tests/surfaces.cpp)
target_link_libraries(surfaces_test PRIVATE PkgConfig::FlightDeps)
add_test(NAME perth_surfaces COMMAND surfaces_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(sport_test tests/sport.cpp)
target_link_libraries(sport_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/sport")
add_test(NAME sport COMMAND sport_test WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/sport")
add_executable(paris_life_test tests/paris_life.cpp)
target_link_libraries(paris_life_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME paris_life COMMAND paris_life_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(traffic_rules_test tests/traffic_rules.cpp)
target_link_libraries(traffic_rules_test PRIVATE glm::glm Threads::Threads)
add_test(NAME traffic_rules COMMAND traffic_rules_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(phase6_test tests/phase6.cpp)
target_link_libraries(phase6_test PRIVATE glm::glm Threads::Threads)
add_test(NAME phase6 COMMAND phase6_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_executable(crowd_test tests/crowd.cpp)
target_link_libraries(crowd_test PRIVATE glm::glm Threads::Threads)
add_test(NAME crowd COMMAND crowd_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
foreach(check IN ITEMS people mobility rail gares ponts champs guichets chatelet navarre hallespie halles_social forum forum_surface brady royal89 foy89 temple89 gares90 quais90 sentier90 marais90 caire port91 canopee91 raoul91 halles92 berges92 sentier92 gares92 vero93 prado93 jacobins93 halles93 vincent93 inspection93 louvre94 forum94 innocents94 verdun94 neuf96 cinq98 sept99 rues100 vivienne boulevards boulevards_gabarit verrieres ventre sentier navigation blue_hour train_follow street_launch mystery mystery_records passport flight_stats galeries galeries_gabarit bourse_sol turbigo montmartre_sud canal canal_walks canal_footbridge cadet_walks montorgueil montorgueil_walks marais maraisnord maraissud maraisrues marais_vie
        sens miron morland village asnier passages rive_sites rivedroite voyageurs deuche city_walks furniture storefront sumo_queue
                       terrace_paths street_intentions gestures street_views corridors parvis_notre_dame paris_arbres)
    add_executable(${check}_test tests/${check}.cpp)
    target_link_libraries(${check}_test PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
    add_test(NAME ${check} COMMAND ${check}_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endforeach()
foreach(flow IN ITEMS local calm peak)
    add_test(NAME hallespie_${flow} COMMAND hallespie_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(hallespie_${flow} PROPERTIES ENVIRONMENT "IKAROS_TRAFFIC=${flow}")
endforeach()
foreach(check IN ITEMS maraisrues marais_vie)
    set_tests_properties(${check} PROPERTIES ENVIRONMENT "IKAROS_TRAFFIC=local")
    foreach(flow IN ITEMS calm peak)
        add_test(NAME ${check}_${flow} COMMAND ${check}_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
        set_tests_properties(${check}_${flow} PROPERTIES ENVIRONMENT "IKAROS_TRAFFIC=${flow}")
    endforeach()
endforeach()
set_tests_properties(corridors PROPERTIES ENVIRONMENT "IKAROS_TRAFFIC=peak")
add_test(NAME corridors_calm COMMAND corridors_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
set_tests_properties(corridors_calm PROPERTIES ENVIRONMENT "IKAROS_TRAFFIC=calm")
add_executable(paris_visual EXCLUDE_FROM_ALL tests/paris_visual.cpp)
target_link_libraries(paris_visual PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)

add_executable(rotor_wash_test tests/rotor_wash.cpp)
target_link_libraries(rotor_wash_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME rotor_wash COMMAND rotor_wash_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

# Keep the stable GL build usable with SDL 3.2 and without a shader compiler.
pkg_check_modules(SDLGPU QUIET sdl3>=3.4)
find_program(IKAROS_GLSLC glslc)
find_program(IKAROS_SPIRV_VAL spirv-val)
if(SDLGPU_FOUND AND IKAROS_GLSLC)
    include(tools/gpu_materials.cmake)
    set(shader_dir "${CMAKE_CURRENT_BINARY_DIR}/gpu")
    file(MAKE_DIRECTORY "${shader_dir}")
    ikaros_gpu_materials("${shader_dir}/generated.glsl" "perth_surfaces.hpp:surfaceFS" "paris_render.hpp:parisFS")
    ikaros_gpu_materials("${shader_dir}/water.glsl" "water_surface.hpp:surfaceGLSL")
    ikaros_gpu_materials("${shader_dir}/airlight.glsl" "airlight.hpp:airlightGLSL")
    ikaros_gpu_materials("${shader_dir}/vegetation.glsl" "vegetation.hpp:plantGLSL")
    set(spirv_files "")
    foreach(name IN ITEMS city.vert city.frag opaque.frag trim.frag glazing.frag reflected.frag
                          depth.vert depth.frag reflection_mask.vert sky.vert sky.frag
                          river.vert river.frag actor.vert actor_depth.vert actor.frag drops.vert drops.frag hud.vert hud.frag
                          airframe.vert airframe.frag trial_draw.vert trial_draw.frag
                          drops.comp trees.comp tree.vert tree_depth.vert temporal.vert temporal.frag temporal_film.frag
                          cinema_occlusion.frag cinema_grade.frag cinema_occlusion_single.frag cinema_grade_single.frag
                          deciduous.vert deciduous.frag deciduous_depth.vert deciduous_depth.frag
                          alpine.vert alpine.frag spruce.vert spruce.frag spruce_depth.vert perth_depth.vert)
        set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/${name}")
        set(output "${shader_dir}/${name}.spv")
        set(extra_sources "")
        if(name STREQUAL "river.frag")
            set(extra_sources "${shader_dir}/water.glsl" "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/water_pixel.glsl")
        endif()
        if(name MATCHES "^(city|opaque|trim|glazing|reflected)[.]frag$")
            # Only these variants include the generated city materials.
            set(extra_sources "${shader_dir}/generated.glsl"
                              "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/lamps.glsl"
                              "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/rivoli.glsl"
                              "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/window_light.glsl"
                              "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/district_pbr.glsl")
        endif()
        if(name MATCHES "^(city|opaque|trim|glazing|reflected|actor|alpine)[.]frag$")
            list(APPEND extra_sources "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/lighting.glsl")
        endif()
        if(name MATCHES "^(city|opaque|trim|glazing|reflected|actor|alpine|deciduous|spruce|sky|river)[.]frag$")
            list(APPEND extra_sources "${shader_dir}/airlight.glsl")
        endif()
        if(name MATCHES "^(deciduous|spruce|city|opaque|trim)[.]frag$")
            list(APPEND extra_sources "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/transition.glsl")
        endif()
        set(defines "")
        if(name MATCHES "^cinema_(occlusion|grade)(_single)?[.]frag$")
            list(APPEND extra_sources "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/cinema.glsl")
            if(name MATCHES "_single[.]frag$")
                string(REPLACE "_single.frag" ".frag" single_input "${name}")
                set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/${single_input}")
                set(defines -DIK_CINEMA_SINGLE=1)
            endif()
        endif()
        if(name STREQUAL "deciduous.vert" OR name STREQUAL "deciduous_depth.vert")
            set(extra_sources "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/deciduous.glsl")
        endif()
        if(name STREQUAL "deciduous.vert")
            set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/tree.vert")
            set(defines -DPARIS_TREES=1)
        elseif(name STREQUAL "actor_depth.vert")
            set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/actor.vert")
            set(defines -DIK_ACTOR_DEPTH=1)
        elseif(name STREQUAL "temporal_film.frag")
            set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/temporal.frag")
            set(defines -DIK_HISTORY_ONLY=1)
        elseif(name STREQUAL "glazing.frag")
            set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/city.frag")
            set(defines -DIK_OPAQUE=1 -DIK_GLAZING=1)
        elseif(name STREQUAL "trim.frag")
            set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/city.frag")
            set(defines -DIK_OPAQUE=1 -DIK_TRIM=1)
        elseif(name STREQUAL "opaque.frag")
            set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/city.frag")
            set(defines -DIK_OPAQUE=1)
        elseif(name STREQUAL "reflected.frag")
            set(input "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/city.frag")
            set(defines -DIK_OPAQUE=1 -DIK_REFLECTED=1)
        endif()
        if(name STREQUAL "alpine.vert")
            list(APPEND extra_sources "${shader_dir}/vegetation.glsl")
        elseif(name MATCHES "^(tree|deciduous|spruce|deciduous_depth|spruce_depth|perth_depth)[.]vert$")
            list(APPEND extra_sources "${shader_dir}/vegetation.glsl"
                                      "${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/canopy_motion.glsl")
        endif()
        set(validate "")
        if(IKAROS_SPIRV_VAL)
            set(validate COMMAND "${IKAROS_SPIRV_VAL}" --target-env vulkan1.1 "${output}")
        endif()
        add_custom_command(OUTPUT "${output}"
            COMMAND "${IKAROS_GLSLC}" --target-env=vulkan1.1 -O ${defines} -I "${shader_dir}" "${input}" -o "${output}"
            ${validate}
            DEPENDS "${input}" ${extra_sources} VERBATIM)
        list(APPEND spirv_files "${output}")
    endforeach()
    add_custom_target(ikaros_shaders DEPENDS ${spirv_files})
    # Prepare static diffuse transport once, alongside the Vulkan shaders.
    add_executable(ikaros_bake EXCLUDE_FROM_ALL src/gpu/bake.cpp)
    target_link_libraries(ikaros_bake PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
    set(paris_geometry assets/paris/seine.ikp assets/paris/metro.iks assets/paris/metro.iks.1
                       assets/paris/metro.iks.2 assets/paris/metro.iks.3 assets/paris/lamps.ikl
                       assets/paris/relief.ikd assets/paris/modenatures.ikd assets/paris/halles.ikh
                       assets/paris/beaubourg.ikh assets/paris/tuileries.ikh assets/paris/chatelet.ikh
                       assets/paris/chapelle.ikh assets/paris/republique.ikh assets/paris/bourse.ikh
                       assets/paris/michel.ikh assets/paris/auxerrois.ikh assets/paris/royal.ikh
                       assets/paris/luxembourg.ikh
                       assets/paris/antin.ikh assets/paris/gervais.ikh assets/paris/sulpice.ikh
                       assets/paris/bourgogne.ikh assets/paris/germain.ikh assets/paris/grace.ikh
                       assets/paris/sorbonne.ikh assets/paris/etienne.ikh assets/paris/arenes.ikh
                       assets/paris/samaritaine.ikh assets/paris/orangerie.ikh assets/paris/chevet.ikh
                       assets/paris/louis.ikh assets/paris/trinite.ikh assets/paris/vincent.ikh
                       assets/paris/lorette.ikh assets/paris/roch.ikh assets/paris/prieure.ikh
                       assets/paris/nicolas.ikh assets/paris/laurent.ikh assets/paris/rouge.ikh
                       assets/paris/galette.ikh assets/paris/tertre.ikh assets/paris/nord.ikh
                       assets/paris/est.ikh assets/paris/lazare.ikh assets/paris/montpar.ikh
                       assets/paris/auster.ikh assets/paris/lafayette.ikh assets/paris/brongniart.ikh
                       assets/paris/branly.ikh assets/paris/canal.ikh assets/paris/observatoire.ikh
                       assets/paris/jussieu.ikh assets/paris/plantes.ikh assets/paris/vosges.ikh
                       assets/paris/monceau.ikh assets/paris/batignolles.ikh assets/paris/champ.ikh
                       assets/paris/temple.ikh assets/paris/beaugrenelle.ikh assets/paris/expo.ikh
                       assets/paris/rex.ikh assets/paris/ima.ikh assets/paris/maillot.ikh
                       assets/paris/maine.ikh assets/paris/arts.ikh assets/paris/denis.ikh
                       assets/paris/martin.ikh assets/paris/quadrige.ikh assets/paris/vendome.ikh
                       assets/paris/dauphine.ikh assets/paris/augustin.ikh assets/paris/bastille.ikh
                       assets/paris/bourbon.ikh assets/paris/chaillot.ikh assets/paris/horloge.ikh
                       assets/paris/hotel.ikh assets/paris/invalides.ikh assets/paris/napoleon.ikh
                       assets/paris/alexandre.ikh assets/paris/sacre.ikh assets/paris/concorde.ikh
                       assets/paris/faubourg.ikh assets/paris/nation.ikh assets/paris/arsenal.ikh
                       assets/paris/vincennes.ikh assets/paris/toits.ikh assets/paris/sommets.ikh
                       assets/paris/montmartre.ikh assets/paris/ponts.ikh assets/paris/champs.ikh
                       assets/paris/guichets.ikh assets/paris/navarre.ikh assets/paris/hallespie.ikh
                       assets/paris/maraissud.ikh assets/paris/maraisrues.ikh assets/paris/maraisnord.ikh
                       assets/paris/sens.ikh assets/paris/miron.ikh assets/paris/morland.ikh assets/paris/village.ikh
                       assets/paris/asnier.ikh assets/paris/passages.ikh assets/paris/megisserie.ikh assets/paris/charlemagne.ikh
                       assets/paris/forum.ikh assets/paris/bassins.ikh assets/paris/canaldetail.ikh
                       assets/paris/montorgueil.ikh assets/paris/galeries.ikh assets/paris/boulevards.ikh assets/paris/vivienne.ikh
                       assets/paris/brady.ikh assets/paris/courroyale.ikh assets/paris/saintefoy.ikh assets/paris/templecour.ikh
                       assets/paris/gares.ikh assets/paris/quais.ikh assets/paris/sentier.ikh assets/paris/marais.ikh
                       assets/paris/caire.ikh assets/paris/portlouvre.ikh assets/paris/parvis.ikh assets/paris/follereau.ikh
                       assets/paris/centrepieton.ikh assets/paris/berges.ikh assets/paris/sentierbis.ikh assets/paris/garesnouveau.ikh
                       assets/paris/vero.ikh assets/paris/prado.ikh assets/paris/saint.ikh assets/paris/vincentbis.ikh
                       assets/paris/louvrebis.ikh assets/paris/innocentsbis.ikh assets/paris/verdunbis.ikh assets/paris/neuf.ikh assets/paris/cinq.ikh assets/paris/sept.ikh assets/paris/ruesfin.ikh assets/paris/faisceaux.ikh
                       assets/paris/tunnelrive.ikh assets/paris/traversees.ikh assets/paris/raccords.ikd
                       assets/paris/porches.ikh assets/paris/hiver.ikx assets/paris/patrimoine.ikh assets/paris/galeriefpv.ikh assets/paris/belleville.ikh assets/paris/lointain.ikh
                       assets/paris/ambroise.ikh assets/paris/blum.ikh assets/paris/spectacles.ikh
                       assets/paris/oberkampf.ikh assets/paris/voltaire.ikh
                       assets/paris/lyon.ikh assets/paris/bercy.ikh assets/paris/aligre.ikh
                       assets/paris/daumesnil.ikh assets/paris/reuilly.ikh
                       assets/paris/croix.ikh assets/paris/gambetta.ikh assets/paris/lachaise.ikh
                       assets/paris/menilmontant.ikh
                       assets/paris/joffrin.ikh assets/paris/clignancourt.ikh assets/paris/poteau.ikh assets/paris/cloys.ikh assets/paris/ornano.ikh assets/paris/ligne2.ikh assets/paris/aiguilles.ikh)
    set(perth_geometry assets/perth/quay.ikp assets/perth/metro.iks assets/perth/bridge.ikv
                       src/perth_bridge.hpp)
    set(indirect_files "")
    foreach(map IN ITEMS paris perth alpine)
        set(output "${shader_dir}/${map}.ikb")
        add_custom_command(OUTPUT "${output}"
            COMMAND ikaros_bake ${map} "${shader_dir}"
            DEPENDS ikaros_bake ${${map}_geometry}
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
        list(APPEND indirect_files "${output}")
    endforeach()
    add_custom_target(ikaros_indirect DEPENDS ${indirect_files})
    # Generate optional caches next to SPIR-V, never inside the source maps.
    # These tools only touch CPU data. The runtime has no encoder dependency.
    add_executable(ikaros_facades EXCLUDE_FROM_ALL tools/bake_facades.cpp
                   tools/third_party/bc7enc/bc7enc.cpp)
    target_link_libraries(ikaros_facades PRIVATE PkgConfig::FlightDeps Threads::Threads)
    add_custom_command(OUTPUT "${shader_dir}/paris.i7c"
        COMMAND ikaros_facades "${shader_dir}/paris.i7c"
        DEPENDS ikaros_facades assets/paris/facades.ikf
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
    add_executable(ikaros_order EXCLUDE_FROM_ALL tools/bake_order.cpp
                   tools/third_party/meshoptimizer/simplifier.cpp
                   tools/third_party/meshoptimizer/vcacheoptimizer.cpp
                   tools/third_party/meshoptimizer/vcacheanalyzer.cpp)
    target_link_libraries(ikaros_order PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
    add_custom_command(OUTPUT "${shader_dir}/paris.iko" "${shader_dir}/paris.ikl2"
        COMMAND ikaros_order "${shader_dir}/paris.iko"
        DEPENDS ikaros_order ${paris_geometry}
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
    add_executable(ikaros_rivoli EXCLUDE_FROM_ALL tools/bake_rivoli.cpp)
    target_link_libraries(ikaros_rivoli PRIVATE PkgConfig::FlightDeps)
    set(rivoli_scans "")
    foreach(material IN ITEMS concrete_floor oak_veneer_01 sandstone_blocks_05)
        foreach(channel IN ITEMS diff nor_gl rough)
            list(APPEND rivoli_scans "tools/materials/rivoli/${material}_${channel}_1k.jpg")
        endforeach()
    endforeach()
    add_custom_command(OUTPUT "${shader_dir}/rivoli.ikm"
        COMMAND ikaros_rivoli "${shader_dir}/rivoli.ikm"
        DEPENDS ikaros_rivoli ${rivoli_scans} fonts/OpenSans-Bold.ttf
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
    add_custom_target(ikaros_city_cache DEPENDS "${shader_dir}/paris.i7c" "${shader_dir}/paris.iko" "${shader_dir}/paris.ikl2"
                                               "${shader_dir}/rivoli.ikm")
    add_executable(ikaros_gpu EXCLUDE_FROM_ALL src/gpu/main.cpp)
    option(IKAROS_SEINE_FILM "Record a silent 60 Hz film after the offscreen Seine inspection" OFF)
    option(IKAROS_BERGES_FILM "Review matched details of the banks, after the timing windows" OFF)
    if(IKAROS_BERGES_FILM)
        target_compile_definitions(ikaros_gpu PRIVATE IKAROS_BERGES_FILM=1)
    endif()
    if(IKAROS_SEINE_FILM OR IKAROS_BERGES_FILM)
        find_program(IKAROS_FFMPEG ffmpeg REQUIRED)
        target_compile_definitions(ikaros_gpu PRIVATE IKAROS_SEINE_FILM=1)
    endif()
    add_executable(ikaros_anneaux EXCLUDE_FROM_ALL src/gpu/anneaux.cpp)
    add_dependencies(ikaros_anneaux ikaros_gpu)
    target_link_libraries(ikaros_anneaux PRIVATE ikaros_light_inputs glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
    include(tools/local_light.cmake)
    add_dependencies(ikaros_gpu ikaros_shaders ikaros_indirect ikaros_city_cache)
    target_link_libraries(ikaros_gpu PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
    foreach(check IN ITEMS gpu_stability gpu_reflections gpu_city gpu_districts gpu_pilot gpu_textures gpu_indexed gpu_temporal gpu_budget gpu_birds gpu_lights gpu_lighting
                           gpu_vans gpu_cycles gpu_festival gpu_traffic gpu_promeneurs
                           gpu_trial_draw gpu_trials gpu_replay ghost_pace iena_guide gpu_endurance gpu_continuity gpu_district_pbr preview_path living_motion
                           replay_cases sector_review input_recovery
                           alpine_scene gpu_perth_life gpu_alpine_life)
        add_executable(${check}_test tests/${check}.cpp)
        target_link_libraries(${check}_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
        add_test(NAME ${check} COMMAND ${check}_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    endforeach()
    set_tests_properties(input_recovery PROPERTIES SKIP_RETURN_CODE 77)
    foreach(check IN ITEMS paris_modenatures paris_visuel rue_terrasses rue_mobilier quartier_route quartier_commerces marches odeon presbytere paris_streets)
        add_executable(${check}_test tests/${check}.cpp)
        target_link_libraries(${check}_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
        add_test(NAME ${check} COMMAND ${check}_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    endforeach()
    add_test(NAME paris_vegetation COMMAND gpu_city_test --vegetation WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    add_dependencies(gpu_lighting_test ikaros_indirect)
    add_executable(gpu_city_cache_test tests/gpu_city_cache.cpp)
    target_link_libraries(gpu_city_cache_test PRIVATE glm::glm PkgConfig::FlightDeps Threads::Threads)
    add_dependencies(gpu_city_cache_test ikaros_city_cache)
    add_test(NAME gpu_city_cache COMMAND gpu_city_cache_test "${shader_dir}"
             WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
else()
    message(STATUS "IKAROS • Optional SDL GPU target needs SDL >= 3.4 and glslc")
endif()

# The SDL 2D launcher starts independently of the 3D game engines. A direct
# build of the OpenGL executable alone still needs no shader compiler.
add_executable(ikaros_menu src/menu/main.cpp)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(ikaros_prepare src/menu/prepare.cpp)
    target_link_libraries(ikaros_prepare PRIVATE glm::glm PkgConfig::FlightDeps)
    add_executable(prepare_test tests/prepare.cpp)
    target_link_libraries(prepare_test PRIVATE PkgConfig::FlightDeps)
    add_test(NAME launcher_preparation COMMAND prepare_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    add_test(NAME launcher_pipe COMMAND bash "${CMAKE_SOURCE_DIR}/tests/prepare.sh"
             $<TARGET_FILE:ikaros_prepare> $<TARGET_FILE:ikaros_menu>)
    set_tests_properties(launcher_pipe PROPERTIES TIMEOUT 20
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
endif()
target_link_libraries(ikaros_menu PRIVATE glm::glm PkgConfig::FlightDeps)
add_dependencies(ikaros_menu ikaros)
foreach(program IN ITEMS ikaros_menu ikaros ikaros_gpu)
    if(TARGET ${program})
        target_link_libraries(${program} PRIVATE rcn3)
    endif()
endforeach()
# Keep full builds (including CI and packaging) strict. The source launcher
# can retry just ikaros_menu and OpenGL if the Vulkan build fails.
add_custom_target(ikaros_launch ALL)
add_dependencies(ikaros_launch ikaros_menu)
if(TARGET ikaros_gpu)
    add_dependencies(ikaros_launch ikaros_gpu)
    target_compile_definitions(ikaros_menu PRIVATE IKAROS_MENU_VULKAN=1)
    add_test(NAME launch_startup COMMAND bash "${CMAKE_SOURCE_DIR}/tests/launch_startup.sh"
             $<TARGET_FILE:ikaros_gpu> $<TARGET_FILE:ikaros>)
    set_tests_properties(launch_startup PROPERTIES TIMEOUT 20)
endif()
add_executable(launch_gl_test tests/launch_gl.cpp)
target_link_libraries(launch_gl_test PRIVATE glm::glm PkgConfig::FlightDeps PkgConfig::LocalAPI Threads::Threads)
add_test(NAME launch_gl COMMAND launch_gl_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
if(IKAROS_GLSLC)
    # Check every OpenGL city variant offline, including Perth without PARIS_IRON.
    set(gl_test_dir "${CMAKE_CURRENT_BINARY_DIR}/gl-city")
    file(MAKE_DIRECTORY "${gl_test_dir}")
    add_test(NAME gl_city_sources COMMAND launch_gl_test --city-shaders WORKING_DIRECTORY "${gl_test_dir}")
    set_tests_properties(gl_city_sources PROPERTIES FIXTURES_SETUP gl_city_sources)
    foreach(variant IN ITEMS perth-base perth-super paris-base paris-super)
        add_test(NAME gl_city_${variant}
            COMMAND "${IKAROS_GLSLC}" --target-env=opengl -fauto-bind-uniforms -fauto-map-locations
                    -c "${variant}.frag" -o "${variant}.spv"
            WORKING_DIRECTORY "${gl_test_dir}")
        set_tests_properties(gl_city_${variant} PROPERTIES FIXTURES_REQUIRED gl_city_sources)
    endforeach()
endif()
foreach(test IN ITEMS launch_menu menu_window site_preview rc_menu)
    add_executable(${test}_test tests/${test}.cpp)
    target_link_libraries(${test}_test PRIVATE glm::glm PkgConfig::FlightDeps)
    add_test(NAME ${test} COMMAND ${test}_test WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(${test} PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy" TIMEOUT 20)
endforeach()
# The menu test also opens the full Paris catalogue and both tunnel routes.
set_tests_properties(launch_menu PROPERTIES TIMEOUT 60)
target_link_libraries(rc_menu_test PRIVATE rcn3)
target_link_libraries(menu_window_test PRIVATE rcn3)
target_link_libraries(launch_menu_test PRIVATE rcn3)
add_test(NAME launch_scripts COMMAND bash packaging/linux/check-launch.sh WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_test(NAME menu_display COMMAND ikaros_menu --check-display WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
set_tests_properties(menu_display PROPERTIES
    ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy;SDL_RENDER_DRIVER=software"
    PASS_REGULAR_EXPRESSION "IKAROS • menu • dummy • software"
    TIMEOUT 15)
