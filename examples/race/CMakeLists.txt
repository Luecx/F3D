# Meshes, random numbers and screenshots are shared with the forest.
set(FOREST ${CMAKE_CURRENT_SOURCE_DIR}/../forest)

add_executable(F3D_Race
    autopilot.cpp
    car_mesh.cpp
    car_physics.cpp
    car_view.cpp
    collision_world.cpp
    driver_keys.cpp
    gate.cpp
    ghost.cpp
    hud.cpp
    landscape.cpp
    main.cpp
    medals.cpp
    piece_shapes.cpp
    pillars.cpp
    pose.cpp
    race.cpp
    race_camera.cpp
    race_scene.cpp
    race_system.cpp
    road_builder.cpp
    scenery_mesh.cpp
    shapes.cpp
    track.cpp
    track_check.cpp
    track_layout.cpp
    track_piece.cpp
    track_world.cpp
    ${FOREST}/mesh_builder.cpp
    ${FOREST}/random.cpp
    ${FOREST}/rock_generator.cpp
    ${FOREST}/screenshot.cpp
    ${FOREST}/tree_generator.cpp)
target_include_directories(F3D_Race PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FOREST})
target_link_libraries(F3D_Race PRIVATE f3d_engine)
if(NOT MSVC)
    target_compile_options(F3D_Race PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Needs no window: the autopilot has to reach the finish.
if(F3D_BUILD_TESTS)
    enable_testing()
    add_test(NAME race_track COMMAND F3D_Race --check)
endif()
