cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" PG_VERSION LIMIT_COUNT 1)
project(pooria_game VERSION ${PG_VERSION} LANGUAGES C)

# ---- options ------------------------------------------------------------------
set(PG_GRAPHICS "AUTO" CACHE STRING "OpenGL flavour: AUTO, GL33, GL21, ES3 or ES2")
option(PG_NULL_WINDOW "Render through EGL without a window system (automated tests)" OFF)
option(PG_WERROR "Treat warnings in our own code as errors" OFF)
option(PG_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
if(MSVC)
  message(FATAL_ERROR "The POORIA runtime needs GCC or Clang. On Windows use MinGW-w64 (MSYS2 UCRT64) or 'zig cc'.")
endif()
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_compile_options(-ffunction-sections -fdata-sections)
if(PG_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

if(EMSCRIPTEN)
  set(PG_PLATFORM WEB)
elseif(ANDROID)
  set(PG_PLATFORM ANDROID)
else()
  set(PG_PLATFORM DESKTOP_GLFW)
endif()
if(PG_GRAPHICS STREQUAL "AUTO")
  if(EMSCRIPTEN OR ANDROID)
    set(PG_GRAPHICS ES3)
  else()
    set(PG_GRAPHICS GL33)
  endif()
endif()
set(gl_GL33 GRAPHICS_API_OPENGL_33)
set(gl_GL21 GRAPHICS_API_OPENGL_21)
set(gl_ES3 GRAPHICS_API_OPENGL_ES3)
set(gl_ES2 GRAPHICS_API_OPENGL_ES2)
if(NOT DEFINED gl_${PG_GRAPHICS})
  message(FATAL_ERROR "PG_GRAPHICS must be AUTO, GL33, GL21, ES3 or ES2")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(TP "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
set(GEN "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${GEN}")

# ---- the POORIA language (unmodified upstream sources) ---------------------------
set(POR "${TP}/pooria-language")
file(GLOB POR_SRC CONFIGURE_DEPENDS "${POR}/src/*.c")
file(GLOB POR_LIB CONFIGURE_DEPENDS "${POR}/lib/*.pooria")
file(GLOB PG_MODULES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/modules/*.pooria")

# The game modules are embedded next to the standard library, so that
# `use Game.` works everywhere without files or paths. The embedder is ours
# (tools/embed.py): upstream's strips only 4 filename characters, which
# registers ".pooria" modules under names like "Vec2.po" that the compiler's
# bare-name lookup ("Vec2") never matches. See THIRD_PARTY_NOTICES.md for
# the documented local patches to the vendored POORIA sources.
add_custom_command(
  OUTPUT "${GEN}/stdlib_gen.c"
  COMMAND ${CMAKE_COMMAND} -E remove_directory "${GEN}/lib"
  COMMAND ${CMAKE_COMMAND} -E make_directory "${GEN}/lib"
  COMMAND ${CMAKE_COMMAND} -E copy ${POR_LIB} ${PG_MODULES} "${GEN}/lib"
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed.py" "${GEN}/lib" "${GEN}/stdlib_gen.c"
  DEPENDS ${POR_LIB} ${PG_MODULES} "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed.py"
  COMMENT "Embedding the POORIA modules" VERBATIM)

add_library(pooria STATIC ${POR_SRC} "${GEN}/stdlib_gen.c")
target_include_directories(pooria PUBLIC "${POR}/src")
# Two symbols are renamed on the command line instead of patching the language:
# native_find() is replaced by the one in runtime/pg_core.c, which adds the game
# natives, and main() of the `por` tool becomes a function the CLI can call.
set_source_files_properties("${POR}/src/natives.c" PROPERTIES COMPILE_DEFINITIONS "native_find=por_core_native_find")
set_source_files_properties("${POR}/src/cli.c" PROPERTIES COMPILE_DEFINITIONS "main=por_cli_main")
target_compile_options(pooria PRIVATE -w)
if(WIN32)
  target_link_libraries(pooria PUBLIC ws2_32)
elseif(NOT EMSCRIPTEN)
  target_link_libraries(pooria PUBLIC m)
endif()

# ---- raylib ------------------------------------------------------------------------
set(RAY "${TP}/raylib/src")
add_library(raylib STATIC "${RAY}/rcore.c" "${RAY}/rshapes.c" "${RAY}/rtextures.c" "${RAY}/rtext.c"
            "${RAY}/rmodels.c" "${RAY}/raudio.c")
target_include_directories(raylib SYSTEM PUBLIC "${RAY}")
target_compile_options(raylib PRIVATE -w)
target_compile_definitions(raylib PUBLIC PLATFORM_${PG_PLATFORM} ${gl_${PG_GRAPHICS}}
  SUPPORT_CUSTOM_FRAME_CONTROL=1 SUPPORT_SCREEN_CAPTURE=0 SUPPORT_AUTOMATION_EVENTS=0
  SUPPORT_FILEFORMAT_JPG=1 SUPPORT_FILEFORMAT_TGA=1 SUPPORT_FILEFORMAT_HDR=1 SUPPORT_FILEFORMAT_FLAC=1)
if(PG_PLATFORM STREQUAL "DESKTOP_GLFW")
  target_include_directories(raylib PRIVATE "${RAY}/external/glfw/include")
  if(PG_NULL_WINDOW)
    target_sources(raylib PRIVATE runtime/platform/glfw_null.c)
    target_link_libraries(raylib PUBLIC dl pthread)
  elseif(APPLE)
    set_source_files_properties("${RAY}/rglfw.c" PROPERTIES COMPILE_OPTIONS "-x;objective-c")
    target_sources(raylib PRIVATE "${RAY}/rglfw.c")
    target_link_libraries(raylib PUBLIC "-framework Cocoa" "-framework IOKit" "-framework CoreFoundation" "-framework QuartzCore"
                          "-framework CoreVideo" "-framework OpenGL" "-framework CoreAudio" "-framework AudioToolbox")
  elseif(WIN32)
    target_sources(raylib PRIVATE "${RAY}/rglfw.c")
    target_link_libraries(raylib PUBLIC opengl32 gdi32 winmm shell32 user32)
  else()
    target_compile_definitions(raylib PRIVATE _GLFW_X11)
    target_sources(raylib PRIVATE "${RAY}/rglfw.c")
    target_link_libraries(raylib PUBLIC dl pthread)
  endif()
endif()

if(PG_PLATFORM STREQUAL "DESKTOP_GLFW" AND PG_GRAPHICS MATCHES "^ES")
  target_link_libraries(raylib PUBLIC GLESv2)
endif()

# ---- Box2D ---------------------------------------------------------------------------
file(GLOB BOX2D_SRC CONFIGURE_DEPENDS "${TP}/box2d/src/*.c")
add_library(box2d STATIC ${BOX2D_SRC})
target_include_directories(box2d SYSTEM PUBLIC "${TP}/box2d/include")
target_compile_options(box2d PRIVATE -w)
if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN AND NOT ANDROID)
  target_link_libraries(box2d PUBLIC pthread)
endif()

# ---- the game runtime ----------------------------------------------------------------
add_custom_command(
  OUTPUT "${GEN}/default_font.c"
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_file.py"
          pg_default_font "${CMAKE_CURRENT_SOURCE_DIR}/runtime/fonts/Vazirmatn-Regular.ttf" "${GEN}/default_font.c"
  DEPENDS tools/embed_file.py runtime/fonts/Vazirmatn-Regular.ttf VERBATIM)
file(GLOB PG_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/runtime/*.c")
add_library(pg_runtime STATIC ${PG_SRC} "${GEN}/default_font.c")
target_include_directories(pg_runtime PUBLIC runtime)
target_compile_definitions(pg_runtime PUBLIC PG_VERSION="${PG_VERSION}")
target_compile_options(pg_runtime PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
if(PG_WERROR)
  target_compile_options(pg_runtime PRIVATE -Werror)
endif()
target_link_libraries(pg_runtime PUBLIC pooria raylib box2d)

# ---- the pooria-game tool ---------------------------------------------------------------
add_executable(pooria-game cli/main.c)
target_link_libraries(pooria-game PRIVATE pg_runtime)
target_compile_definitions(pooria-game PRIVATE PG_GRAPHICS_NAME="${PG_GRAPHICS}")
if(PG_NULL_WINDOW)
  target_compile_definitions(pooria-game PRIVATE PG_NULL_WINDOW_BUILD=1)
endif()
target_compile_options(pooria-game PRIVATE -Wall -Wextra)
if(WIN32)
  # the compiler's nesting limits are tuned for a deep stack (see upstream Makefile)
  target_link_options(pooria-game PRIVATE -Wl,--stack,33554432 -static)
endif()
if(NOT APPLE)
  target_link_options(pooria-game PRIVATE -Wl,--gc-sections)
endif()
