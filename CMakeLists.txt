cmake_minimum_required(VERSION 3.20)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(
        Space
        LANGUAGES C CXX
)

include(FetchContent)

fetchcontent_declare(
        freyr
        GIT_REPOSITORY "https://github.com/gilmar-sales/Freyr.git"
        GIT_TAG "v0.45.0"
)

fetchcontent_declare(
        freya
        GIT_REPOSITORY "https://github.com/gilmar-sales/Freya.git"
        GIT_TAG "v0.75.0"
)

# Freyr creates Skirnir and simdjson before shared Freya can enable PIC.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
fetchcontent_makeavailable(freyr freya)

list(APPEND CMAKE_MODULE_PATH "${freya_SOURCE_DIR}/cmake")

include(CompileShaders)

cmake_policy(SET CMP0002 NEW)

file(GLOB_RECURSE SPACE_SRC Source/**.cpp Source/**.hpp)

add_executable(Space ${SPACE_SRC}
        Source/Containers/ArenaAllocator.hpp)

target_compile_features(Space PUBLIC cxx_std_26)

target_link_libraries(Space freyr::freyr Freya::Freya SDL3::SDL3)

target_include_directories(Space PUBLIC Source)

target_precompile_headers(Space PUBLIC
        <memory>
)
if (WIN32)
    if (MSVC)
        target_compile_options(Space PUBLIC "/bigobj")
    else ()
        target_compile_options(Space PUBLIC "-Wa,-mbig-obj")
        target_compile_options(Space PRIVATE "-Os")
    endif ()
endif (WIN32)

file(COPY Resources DESTINATION ${CMAKE_BINARY_DIR})

# Bundle the UI font and its license from the pinned Freya distribution.
set(SPACE_FONTS "${freya_SOURCE_DIR}/Examples/Common/Resources/Fonts")
file(COPY "${SPACE_FONTS}/NotoSans-Regular.ttf" "${SPACE_FONTS}/OFL.txt"
     DESTINATION "${CMAKE_BINARY_DIR}/Resources/Fonts")

find_program(GLSLC glslc REQUIRED)
set(SPACE_SKY "${CMAKE_BINARY_DIR}/Resources/Shaders/universe.frag.spv")
add_custom_command(
    OUTPUT "${SPACE_SKY}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/Resources/Shaders"
    COMMAND "${GLSLC}" --target-env=vulkan1.3 -O
            "-I${freya_SOURCE_DIR}/Shaders" "-I${freya_SOURCE_DIR}/Shaders/Include"
            -MD -MF "${SPACE_SKY}.d" -o "${SPACE_SKY}" "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/universe.frag"
    DEPENDS Shaders/universe.frag
    DEPFILE "${SPACE_SKY}.d"
    VERBATIM
)
add_custom_target(SpaceSky DEPENDS "${SPACE_SKY}")
add_dependencies(Space Shaders SpaceSky)
