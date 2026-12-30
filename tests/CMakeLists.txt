# Every test is a program of its own. Tests that need a GPU return 77 if there is no OpenGL 4.6 context.
function(f3d_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE f3d_engine)
    target_compile_definitions(${name} PRIVATE
        F3D_TEST_ASSET_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/assets"
        F3D_TESTS_USE_EGL=$<BOOL:${F3D_TESTS_USE_EGL}>)
    if(NOT MSVC)
        target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
endfunction()

f3d_add_test(test_ecs)
f3d_add_test(test_math)
f3d_add_test(test_instances)
f3d_add_test(test_ocean)
f3d_add_test(test_particles)
f3d_add_test(test_shield_hits)
f3d_add_test(test_loaders)
f3d_add_test(test_gpu_layout)
f3d_add_test(test_resources)
f3d_add_test(test_rendering)
