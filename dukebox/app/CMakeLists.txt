# The player's side of a port: launcher, menu, settings, building the game code, main loop.
# Nothing third-party is committed: FreeType and RmlUi are fetched at pinned tags, the fonts are downloaded and
# checked against their SHA-256. Licences: THIRD_PARTY_NOTICES.md.
find_package(SDL3 REQUIRED CONFIG)
# Silences a third-party target's warnings (cl and clang-cl spell it /w, everything else -w).
set(DUKE_NO_WARNINGS -w)

set(DUKE_FREETYPE_TAG VER-2-14-3)
set(DUKE_RMLUI_TAG 6.3)

# Variables set inside a function stay local, so BUILD_SHARED_LIBS and the dependency options do
# not leak into the engine or the port.
function(_duke_fetch_frontend_deps)
  set(BUILD_SHARED_LIBS OFF)
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  # Third-party code is not ours to fix: no warnings-as-errors, quiet warnings.
  set(CMAKE_COMPILE_WARNING_AS_ERROR OFF)

  # FreeType: only the TrueType path is needed (fonts are plain .ttf).
  set(FT_DISABLE_ZLIB ON)
  set(FT_DISABLE_BZIP2 ON)
  set(FT_DISABLE_PNG ON)
  set(FT_DISABLE_HARFBUZZ ON)
  set(FT_DISABLE_BROTLI ON)
  set(SKIP_INSTALL_ALL ON)
  FetchContent_Declare(duke_freetype
    GIT_REPOSITORY https://github.com/freetype/freetype.git
    GIT_TAG ${DUKE_FREETYPE_TAG}
    GIT_SHALLOW TRUE
    GIT_PROGRESS FALSE)
  FetchContent_MakeAvailable(duke_freetype)
  if(NOT TARGET Freetype::Freetype)
    add_library(Freetype::Freetype ALIAS freetype)
  endif()
  # RmlUi calls find_package(Freetype); the target above is what it actually checks for. Stop the
  # module from picking up some other FreeType installed on the machine.
  set(CMAKE_DISABLE_FIND_PACKAGE_Freetype TRUE)

  set(RMLUI_SAMPLES OFF)
  set(BUILD_TESTING OFF)
  set(RMLUI_FONT_ENGINE freetype)
  set(RMLUI_LUA_BINDINGS OFF)
  set(RMLUI_PRECOMPILED_HEADERS OFF)
  set(RMLUI_COMPILER_OPTIONS OFF)
  set(RMLUI_INSTALL_RUNTIME_DEPENDENCIES OFF)
  FetchContent_Declare(duke_rmlui
    GIT_REPOSITORY https://github.com/mikke89/RmlUi.git
    GIT_TAG ${DUKE_RMLUI_TAG}
    GIT_SHALLOW TRUE
    GIT_PROGRESS FALSE)
  FetchContent_MakeAvailable(duke_rmlui)
  # Third-party code: its warnings are not ours to act on, keep the build log readable.
  foreach(t freetype rmlui_core rmlui_debugger)
    if(TARGET ${t})
      target_compile_options(${t} PRIVATE ${DUKE_NO_WARNINGS})
    endif()
  endforeach()
  set(DUKE_RMLUI_SOURCE_DIR ${duke_rmlui_SOURCE_DIR} PARENT_SCOPE)
endfunction()
_duke_fetch_frontend_deps()

# Fonts (SIL OFL 1.1). Downloaded once per build tree and verified; only the files the launcher
# uses are kept, with their licences.
set(DUKE_FONTS ${CMAKE_BINARY_DIR}/duke_fonts CACHE INTERNAL "")
function(_duke_fetch_font name url sha256)
  set(zip ${CMAKE_BINARY_DIR}/_deps/${name}.zip)
  set(stamp ${DUKE_FONTS}/${name}.stamp)
  if(EXISTS ${stamp})
    return()
  endif()
  message(STATUS "dukebox: downloading ${name} font")
  file(DOWNLOAD ${url} ${zip} EXPECTED_HASH SHA256=${sha256} TLS_VERIFY ON STATUS st)
  list(GET st 0 code)
  if(NOT code EQUAL 0)
    message(FATAL_ERROR "dukebox: download of ${url} failed: ${st}")
  endif()
  set(tmp ${CMAKE_BINARY_DIR}/_deps/${name}_extract)
  file(REMOVE_RECURSE ${tmp})
  file(ARCHIVE_EXTRACT INPUT ${zip} DESTINATION ${tmp})
  set(${name}_EXTRACTED ${tmp} PARENT_SCOPE)
endfunction()

if(NOT EXISTS ${DUKE_FONTS}/Inter.stamp)
  _duke_fetch_font(Inter
    https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip
    9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e)
  file(MAKE_DIRECTORY ${DUKE_FONTS})
  foreach(f Inter-Regular.ttf Inter-SemiBold.ttf Inter-Bold.ttf)
    file(COPY_FILE ${Inter_EXTRACTED}/extras/ttf/${f} ${DUKE_FONTS}/${f})
  endforeach()
  file(COPY_FILE ${Inter_EXTRACTED}/LICENSE.txt ${DUKE_FONTS}/Inter-LICENSE.txt)
  file(REMOVE_RECURSE ${Inter_EXTRACTED})
  file(WRITE ${DUKE_FONTS}/Inter.stamp "4.1\n")
endif()
if(NOT EXISTS ${DUKE_FONTS}/PromptFont.stamp)
  _duke_fetch_font(PromptFont
    https://github.com/Shinmera/promptfont/releases/download/v1.10/promptfont.zip
    8fbfd3fbdeecccbd8c73042679ec5d0573c591c0516e2a61170fd4fb9975ae7d)
  file(MAKE_DIRECTORY ${DUKE_FONTS})
  file(GLOB_RECURSE _pf_ttf ${PromptFont_EXTRACTED}/promptfont.ttf)
  file(GLOB_RECURSE _pf_lic ${PromptFont_EXTRACTED}/LICENSE.txt)
  if(NOT _pf_ttf OR NOT _pf_lic)
    message(FATAL_ERROR "dukebox: promptfont.zip has no promptfont.ttf / LICENSE.txt")
  endif()
  list(GET _pf_ttf 0 _pf_ttf)
  list(GET _pf_lic 0 _pf_lic)
  file(COPY_FILE ${_pf_ttf} ${DUKE_FONTS}/promptfont.ttf)
  file(COPY_FILE ${_pf_lic} ${DUKE_FONTS}/PromptFont-LICENSE.txt)
  file(REMOVE_RECURSE ${PromptFont_EXTRACTED})
  file(WRITE ${DUKE_FONTS}/PromptFont.stamp "1.10\n")
endif()

set(_be ${DUKE_RMLUI_SOURCE_DIR}/Backends)
add_library(duke_app STATIC src/main.cpp src/settings.cpp src/builder.cpp src/launcher.cpp src/launcher_model.cpp src/menu_ui.cpp
  src/overlay.cpp src/soft_render.cpp src/sdl_image_shim.cpp src/control.cpp ${_be}/RmlUi_Platform_SDL.cpp ${_be}/RmlUi_Renderer_SDL.cpp)
target_include_directories(duke_app PUBLIC include PRIVATE src src/shim ${_be})
target_include_directories(duke_app SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/third_party/tomlplusplus/include)
target_compile_definitions(duke_app PRIVATE RMLUI_SDL_VERSION_MAJOR=3)
target_link_libraries(duke_app PUBLIC duke_gpu duke_audio duke_input PRIVATE RmlUi::RmlUi)
if(NOT WIN32)
  target_link_libraries(duke_app PRIVATE ${CMAKE_DL_LIBS})
endif()
set_source_files_properties(${_be}/RmlUi_Platform_SDL.cpp ${_be}/RmlUi_Renderer_SDL.cpp PROPERTIES COMPILE_OPTIONS -w)
set(DUKE_ROOT ${PROJECT_SOURCE_DIR} CACHE INTERNAL "")
set(DUKE_APP_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "")
include(cmake/port.cmake)
