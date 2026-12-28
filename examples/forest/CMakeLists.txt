add_executable(F3D_Forest
    forest_scene.cpp
    main.cpp
    mesh_builder.cpp
    plant_generator.cpp
    random.cpp
    river_valley.cpp
    rock_generator.cpp
    screenshot.cpp
    tree_generator.cpp
    valley_mesh.cpp)
target_link_libraries(F3D_Forest PRIVATE f3d_engine)
if(NOT MSVC)
    target_compile_options(F3D_Forest PRIVATE -Wall -Wextra -Wpedantic)
endif()
