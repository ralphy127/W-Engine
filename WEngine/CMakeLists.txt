file(GLOB_RECURSE W_ENGINE_SRC CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE W_ENGINE_HEADERS CONFIGURE_DEPENDS include/WEngine/*.h)

add_library(WEngine ${W_ENGINE_SRC} ${W_ENGINE_HEADERS})

target_include_directories(WEngine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(WEngine
    PUBLIC
        Utils
        ${W_ENGINE_SDL2_TARGET}
        ${W_ENGINE_SDL2_IMAGE_TARGET}
)
