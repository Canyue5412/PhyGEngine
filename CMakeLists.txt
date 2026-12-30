cmake_minimum_required(VERSION 3.12)

if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>")
endif()

project(PhyGEngine LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(PHY_BUILD_APP "Build the Vulkan + GLFW PhyGEngine application" ON)
option(PHY_BUILD_TESTS "Build Eigen-only physics unit tests" ON)

if(MSVC)
    add_compile_options(/MP /utf-8 /W3)
endif()

find_package(Eigen3 REQUIRED)
add_library(PhyGPhysics STATIC
    src/physics/RigidBody.cpp
    src/physics/CollisionDetection.cpp
    src/physics/PhysicsWorld.cpp
    src/physics/Integrator.cpp
)
target_include_directories(PhyGPhysics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(PhyGPhysics PUBLIC Eigen3::Eigen)

if(PHY_BUILD_APP)
    find_package(Vulkan REQUIRED)
    find_package(glfw3 REQUIRED)
    set(SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    if(NOT Vulkan_GLSLC_EXECUTABLE)
        find_program(Vulkan_GLSLC_EXECUTABLE glslc HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")
    endif()
    if(Vulkan_GLSLC_EXECUTABLE)
        set(GLSLC_EXECUTABLE "${Vulkan_GLSLC_EXECUTABLE}")
        add_subdirectory(shaders)
    else()
        message(WARNING "glslc not found, shaders won't be compiled")
    endif()

    add_executable(PhyGEngine
        src/main.cpp
        src/render/Camera.cpp
        src/render/Mesh.cpp
        src/render/Render.cpp
        src/render/Shader.cpp
        src/render/VulkanBuffer.cpp
        src/render/VulkanContext.cpp
        src/render/VulkanDescriptors.cpp
        src/render/VulkanPipeline.cpp
        src/scene/Scene.cpp
    )
    target_link_libraries(PhyGEngine PRIVATE PhyGPhysics Vulkan::Vulkan glfw)
    target_compile_definitions(PhyGEngine PRIVATE SHADER_DIR="${SHADER_OUTPUT_DIR}")

    install(TARGETS PhyGEngine RUNTIME DESTINATION bin)
    if(TARGET CompileShaders)
        add_dependencies(PhyGEngine CompileShaders)
        get_property(_is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
        if(_is_multi_config)
            add_custom_command(TARGET PhyGEngine POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${SHADER_OUTPUT_DIR}" "$<TARGET_FILE_DIR:PhyGEngine>/shaders"
                COMMENT "Deploying shaders to output directory"
                VERBATIM
            )
        endif()
        install(FILES ${SHADER_BINARIES} DESTINATION bin/shaders)
    endif()
endif()

if(PHY_BUILD_TESTS)
    enable_testing()
    add_executable(PhyGPhysicsTests tests/PhysicsTests.cpp src/render/Mesh.cpp)
    target_link_libraries(PhyGPhysicsTests PRIVATE PhyGPhysics)
    add_test(NAME PhyGPhysicsTests COMMAND PhyGPhysicsTests)
endif()
