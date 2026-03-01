cmake_minimum_required(VERSION 3.10)

# 编译器检查
if(NOT WIN32)
    # Linux/WSL 环境
    if(NOT CMAKE_C_COMPILER)
        find_program(CMAKE_C_COMPILER gcc clang)
    endif()
    if(NOT CMAKE_CXX_COMPILER)
        find_program(CMAKE_CXX_COMPILER g++ clang++)
    endif()
    
    if(NOT CMAKE_C_COMPILER OR NOT CMAKE_CXX_COMPILER)
        message(FATAL_ERROR "No C/C++ compiler found. Install with: sudo apt install build-essential")
    endif()
    
    message(STATUS "C Compiler: ${CMAKE_C_COMPILER}")
    message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
endif()

if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project("PhyGEngine")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /ZI /MP /openmp")
    add_compile_options(/utf-8 /W3)
endif()

# Eigen3 配置
if(WIN32)
    set(CMAKE_PREFIX_PATH "D:/Programming Software/Eigen3" ${CMAKE_PREFIX_PATH})
    find_package(Eigen3 QUIET)
else()
    find_package(Eigen3 3.3 REQUIRED)
endif()

# Vulkan配置
if(WIN32)
    find_package(Vulkan REQUIRED)
else()
    find_package(Vulkan REQUIRED)
endif()

# GLFW配置
if(WIN32)
    set(glfw3_DIR "D:/Programming Software/glfw/lib/cmake/glfw3")
    find_package(glfw3 QUIET)
else()
    find_package(glfw3 REQUIRED)
endif()

# glslc配置
set(GLSLC_EXECUTABLE ${Vulkan_GLSLC_EXECUTABLE})
if(NOT GLSLC_EXECUTABLE)
    message(WARNING "glslc not found, shaders won't be compiled")
    set(GLSLC_EXECUTABLE "NOTFOUND")
endif()
set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
add_subdirectory(shaders)

# ========== 目标 ==========
file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.hpp")

add_executable(PhyGEngine ${SOURCES})

# 确保着色器先编译
if(TARGET CompileShaders)
    add_dependencies(${PROJECT_NAME} CompileShaders)
endif()

# 着色器路径宏（代码中使用）
target_compile_definitions(${PROJECT_NAME} PRIVATE
    SHADER_DIR="${SHADER_OUTPUT_DIR}"
)

target_include_directories(PhyGEngine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(PhyGEngine PRIVATE
    Vulkan::Vulkan
    Eigen3::Eigen
    glfw
)

# 复制着色器到可执行文件目录（安装步骤）
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${SHADER_OUTPUT_DIR}
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMENT "Deploying shaders to output directory"
)

# 安装规则
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
install(DIRECTORY ${SHADER_OUTPUT_DIR} DESTINATION bin)
