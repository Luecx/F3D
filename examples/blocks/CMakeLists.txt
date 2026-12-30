# The mesh builder and screenshots are shared with the forest.
set(FOREST ${CMAKE_CURRENT_SOURCE_DIR}/../forest)

add_executable(F3D_Blocks
    block_scene.cpp
    block_shapes.cpp
    crate_fire_system.cpp
    main.cpp
    particle_effects.cpp
    ${FOREST}/mesh_builder.cpp
    ${FOREST}/screenshot.cpp)
target_include_directories(F3D_Blocks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FOREST})
target_link_libraries(F3D_Blocks PRIVATE f3d_engine)
if(NOT MSVC)
    target_compile_options(F3D_Blocks PRIVATE -Wall -Wextra -Wpedantic)
endif()
