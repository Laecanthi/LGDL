cmake_minimum_required(VERSION 3.26)

project(LGDL)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# -----------------------------
# FetchContent
# -----------------------------
include(FetchContent)

# -----------------------------
# GLFW
# -----------------------------
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)

FetchContent_MakeAvailable(glfw)

# -------------------------
# GLAD
# -------------------------

add_library(glad
    thirdparty/glad/src/glad.c
)

target_include_directories(glad PUBLIC
    thirdparty/glad/include
)

# -------------------------
# LGDL Library
# -------------------------
add_library(LGDL
    src/core/LGDL.cpp
    src/renderer/RendererCore.cpp
    src/renderer/RendererDraw.cpp
    src/renderer/RendererInternal.cpp
    src/graphics/Mesh.cpp
    src/graphics/Shader.cpp
    src/graphics/Primitive.cpp
    src/graphics/Glyphs.cpp
    src/utils/FileIO.cpp
    src/utils/Math.cpp
    src/graphics/Texture.cpp
    thirdparty/stb/stb_image.cpp
)

target_include_directories(LGDL PUBLIC
    include
    thirdparty
)

target_include_directories(LGDL PRIVATE
    ${glad_SOURCE_DIR}/include
)

target_link_libraries(LGDL PRIVATE
    glad
)

target_link_libraries(LGDL PUBLIC
    glfw
    opengl32
)

# -----------------------------
# Copy assets
# -----------------------------
set(LGDL_ASSETS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets" CACHE INTERNAL "")

function(LGDL_copy_assets TARGET_NAME)
    add_custom_command(
        TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            "${LGDL_ASSETS_DIR}"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/assets"
        COMMENT "[LGDL] Copying assets to ${TARGET_NAME} output directory"
    )
endfunction()

function(LGDL_copy_user_assets TARGET_NAME)
    add_custom_command(
        TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/assets"
        COMMENT "[LGDL] Copying user assets"
    )
endfunction()