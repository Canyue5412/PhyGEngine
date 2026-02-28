cmake_minimum_required(VERSION 3.10)

if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project("PhyGEngine")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zi /MP /openmp")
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
    find_package(Vulkan QUIET)
else()
    find_package(Vulkan REQUIRED)
endif()

# ========== 目标 ==========
add_executable(PhyGEngine "PhyGEngine.cpp" "PhyGEngine.h")

target_link_libraries(PhyGEngine PRIVATE
    Vulkan::Vulkan
    Eigen3::Eigen
)

if(CMAKE_VERSION VERSION_GREATER 3.12)
    set_property(TARGET PhyGEngine PROPERTY CXX_STANDARD 20)
endif()