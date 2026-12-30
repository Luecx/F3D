# The mesh builder and screenshots are shared with the forest, the car with the race.
set(FOREST ${CMAKE_CURRENT_SOURCE_DIR}/../forest)
set(RACE ${CMAKE_CURRENT_SOURCE_DIR}/../race)

add_executable(F3D_Blocks
    block_scene.cpp
    block_shapes.cpp
    crate_fire_system.cpp
    hologram_show_system.cpp
    main.cpp
    particle_effects.cpp
    shield_target_system.cpp
    whole_car.cpp
    ${FOREST}/mesh_builder.cpp
    ${FOREST}/screenshot.cpp
    ${RACE}/car_mesh.cpp
    ${RACE}/pose.cpp
    ${RACE}/shapes.cpp)
target_include_directories(F3D_Blocks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FOREST} ${RACE})
target_link_libraries(F3D_Blocks PRIVATE f3d_engine)
if(NOT MSVC)
    target_compile_options(F3D_Blocks PRIVATE -Wall -Wextra -Wpedantic)
endif()
