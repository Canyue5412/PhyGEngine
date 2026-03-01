# shaders/CMakeLists.txt - 着色器编译模块

# 需要主文件传递 glslc 路径
if(NOT GLSLC_EXECUTABLE)
    message(FATAL_ERROR "GLSLC_EXECUTABLE not defined! Call from main CMakeLists.txt")
endif()

# 输出目录（使用主文件传递的路径或默认）
if(NOT SHADER_OUTPUT_DIR)
    set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR})
endif()

# 创建输出目录
file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})

# 自动发现所有着色器源文件
file(GLOB SHADER_SOURCES 
    "${CMAKE_CURRENT_SOURCE_DIR}/*.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.frag"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.comp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.geom"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.tesc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.tese"
)

set(SHADER_BINARIES)

foreach(SHADER_SOURCE ${SHADER_SOURCES})
    # 获取文件名
    get_filename_component(SHADER_NAME ${SHADER_SOURCE} NAME)
    set(SHADER_OUTPUT "${SHADER_OUTPUT_DIR}/${SHADER_NAME}.spv")
    
    # 检测着色器类型（用于消息显示）
    get_filename_component(SHADER_EXT ${SHADER_SOURCE} EXT)
    
    # 添加编译命令
    add_custom_command(
        OUTPUT ${SHADER_OUTPUT}
        COMMAND ${GLSLC_EXECUTABLE}
                ${SHADER_SOURCE}
                -o ${SHADER_OUTPUT}
                # -O                        # 发布时开启优化
                # -g                        # 调试信息
                # --target-env=vulkan1.2
        DEPENDS ${SHADER_SOURCE}
        COMMENT "Building SPIR-V: ${SHADER_NAME}${SHADER_EXT} -> ${SHADER_NAME}.spv"
        VERBATIM
    )
    
    list(APPEND SHADER_BINARIES ${SHADER_OUTPUT})
    
    # 安装规则（可选）
    # install(FILES ${SHADER_OUTPUT} DESTINATION bin/shaders)
endforeach()

# 创建聚合目标
add_custom_target(CompileShaders ALL DEPENDS ${SHADER_BINARIES})

# 导出变量给父作用域
set(SHADER_BINARIES ${SHADER_BINARIES} PARENT_SCOPE)
set(SHADER_OUTPUT_DIR ${SHADER_OUTPUT_DIR} PARENT_SCOPE)

message(STATUS "Found ${SHADER_SOURCES} shader(s) in ${CMAKE_CURRENT_SOURCE_DIR}")