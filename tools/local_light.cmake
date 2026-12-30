# The renderer never links Embree. Install the precomputed IKZ1 files next
# to the shaders. Fingerprint geometry at configure time, not during flight.
function(ikaros_light_revision map)
    set(inputs tools/bake_local_light.cpp tools/local_light_bake.hpp ${ARGN})
    set(hashes "")
    foreach(input IN LISTS inputs)
        set(path "${CMAKE_CURRENT_SOURCE_DIR}/${input}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
        file(SHA256 "${path}" hash)
        string(APPEND hashes "${input} ${hash}\n")
    endforeach()
    string(SHA256 digest "${hashes}")
    string(SUBSTRING "${digest}" 0 8 revision)
    set(${map}_revision "0x${revision}u" PARENT_SCOPE)
endfunction()

set(city_geometry src/perth.hpp src/metro.hpp src/storefront.hpp src/storefront_data.inc
                  src/storefront_render.hpp)
ikaros_light_revision(paris src/quais_alignement.hpp src/quais_profils.hpp src/paris_essences.hpp src/quai_louvre.hpp src/quai_petit_pont.hpp src/parvis_notre_dame.hpp
                      src/tuileries_path.hpp src/paris_pont_iena.hpp src/paris_pont_alexandre.hpp
                      tools/arcade_light.hpp ${paris_geometry} ${city_geometry} src/rivoli_gallery.hpp)
ikaros_light_revision(perth ${perth_geometry} ${city_geometry})
ikaros_light_revision(alpine src/world.hpp src/shore.hpp src/mesh.hpp src/alpine.hpp)
add_library(ikaros_light_inputs INTERFACE)
target_compile_definitions(ikaros_light_inputs INTERFACE
    "IKAROS_LIGHT_REVISIONS=${paris_revision},${perth_revision},${alpine_revision}")
target_link_libraries(ikaros_gpu PRIVATE ikaros_light_inputs)

set(light_files "")
set(light_samples "${shader_dir}")
foreach(zone IN ITEMS rivoli halles bretagne thorigny sevigne rosiers sully sens beauvais village eginhard morland megisserie forum galeries louvre boulevards vivienne brady vendomecour caire vero prado quay chalet)
    set(input "${CMAKE_CURRENT_SOURCE_DIR}/assets/light/${zone}.ikz")
    if(EXISTS "${input}")
        set(output "${shader_dir}/${zone}.ikz")
        add_custom_command(OUTPUT "${output}" DEPENDS "${input}"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${input}" "${output}" VERBATIM)
        list(APPEND light_files "${output}")
    else()
        # A first bake must work even when no optional files are installed.
        set(light_samples "")
    endif()
endforeach()
add_custom_target(ikaros_light_files DEPENDS ${light_files})
add_dependencies(ikaros_gpu ikaros_light_files)

add_executable(gpu_local_test tests/gpu_local.cpp)
target_link_libraries(gpu_local_test PRIVATE glm::glm ikaros_light_inputs)
add_dependencies(gpu_local_test ikaros_shaders ikaros_light_files)
if(light_samples)
    add_test(NAME gpu_local COMMAND gpu_local_test "${shader_dir}" --check-files)
else()
    add_test(NAME gpu_local COMMAND gpu_local_test "${shader_dir}")
endif()

find_package(embree 4 QUIET CONFIG)
if(TARGET embree)
    add_executable(ikaros_local_light EXCLUDE_FROM_ALL tools/bake_local_light.cpp)
    target_link_libraries(ikaros_local_light PRIVATE ikaros_light_inputs glm::glm
                          PkgConfig::FlightDeps Threads::Threads embree)
    add_executable(local_bake_test tests/local_bake.cpp)
    target_link_libraries(local_bake_test PRIVATE ikaros_light_inputs glm::glm Threads::Threads embree)
    add_dependencies(local_bake_test ikaros_light_files)
    add_test(NAME local_bake COMMAND local_bake_test ${light_samples})
endif()
