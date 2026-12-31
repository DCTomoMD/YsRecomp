cmake_minimum_required(VERSION 3.24)
project(YsRecomp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Single-configuration generators (Ninja, Makefiles): Release unless chosen otherwise. The multi-configuration ones
# (Visual Studio, Ninja Multi-Config) pick it at build time (--config Release).
get_property(YS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT YS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Operating system: compiler flags, host layer sources (runtime/host), generated-code flags and the executable's
# resources. Each file defines PLATFORM_HOST_SOURCES, PLATFORM_HOST_LIBRARIES, platform_generated_code(target),
# platform_app_executable(target), platform_sdl(target), PLATFORM_USER_DIR and PLATFORM_PACKAGE_TEST.
# Edition (USA / JP) differences never go there.
if(WIN32)
    include(cmake/platform_windows.cmake)
elseif(APPLE)
    include(cmake/platform_macos.cmake)
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME} (Windows and macOS only: cmake/platform_*.cmake)")
endif()

# All .exe files in build\Release (PCERecomp's too), where the scripts look for them.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# User's disc and BIOS (roms/, outside Git), per edition: -DYS_USA_CUE=... -DYS_USA_BIOS=... pick the files; left
# empty, roms/<upstream name> and then roms/usa/ (disc) or roms/bios/ (BIOS) (cmake/ys_edition.cmake, ys_rom_file).
# JP edition: -DYS_JP_CUE=... -DYS_JP_BIOS=... (System Card 3.0); left empty, roms/jp/ and roms/bios/ only.
include(cmake/ys_edition.cmake)
ys_rom_file(YS_USA_CUE "Ys Book I & II (USA).cue" usa "USA disc (.cue)")
ys_rom_file(YS_USA_BIOS "[BIOS] TurboGrafx CD System Card (USA) (v2.0).pce" bios "USA System Card 2.0 (.pce)")
ys_rom_file(YS_JP_CUE "Ys I & II (Japan).cue" jp "Japan disc (.cue)" SUBFOLDER_ONLY)
ys_rom_file(YS_JP_BIOS "syscard3.pce" bios "Japan System Card 3.0 (.pce)" SUBFOLDER_ONLY)

# PCERecomp (the emulated console and the tools): the working copy next to this folder (..\PCERecomp) when it
# exists (development of both projects side by side), otherwise the submodule in external/PCERecomp (a clone made
# with --recursive). PCERECOMP_DIR picks another one.
set(PCERECOMP_DIR "" CACHE PATH "PCERecomp folder")
if(NOT PCERECOMP_DIR)
    if(EXISTS "${CMAKE_SOURCE_DIR}/../PCERecomp/CMakeLists.txt")
        get_filename_component(PCERECOMP_DIR "${CMAKE_SOURCE_DIR}/../PCERecomp" ABSOLUTE)
    else()
        set(PCERECOMP_DIR "${CMAKE_SOURCE_DIR}/external/PCERecomp")
    endif()
endif()
if(NOT EXISTS "${PCERECOMP_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "PCERecomp not found at ${PCERECOMP_DIR} (git submodule update --init, or -DPCERECOMP_DIR=...)")
endif()
set(PCE_TEST_CUE "${YS_USA_CUE}")  # PCERecomp's cd_image test also checks the Ys disc
set(PCE_GAME_TRACE ON)          # pce_trace is built here (with the Ys extension)
add_subdirectory("${PCERECOMP_DIR}" pcerecomp)
set(GG_TRACE "${PCERECOMP_DIR}/tools/reference_trace/build/Release/gg_trace${CMAKE_EXECUTABLE_SUFFIX}")

# SDL3, downloaded and built as a static library (no DLL needed next to the .exe).
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
# The official release file, with its SHA256 as published on the release page (checked on download).
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.2.30/SDL3-3.2.30.tar.gz
    URL_HASH SHA256=4c3b09330d866dc52eb65b66259a6684ad387252ca8c57901b3a2b534eb42e3d
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(SDL3)
platform_sdl(SDL3-static)

# Cross-file optimization (LTCG) in Release, for our targets (SDL, created above, is left out):
# the hardware clock calls small functions from several files on every instruction.
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)

# runtime/app (this project) next to runtime/{cpu,pce,cd,bios} (PCERecomp)
include_directories(runtime)

# PC version: portable configuration and identification of the disc chosen by the player.
add_library(pce_app STATIC
    runtime/app/config.c
    runtime/app/disc_id.c
    runtime/app/session_edition.c
    runtime/app/savestate.c
    runtime/app/session_state.c
    runtime/app/bios_file.c
    runtime/app/volume.c
    runtime/app/menu.c
    runtime/app/menu_font.c
    runtime/app/menu_chip.c
    runtime/app/input.c
    runtime/app/intro_skip.c
    runtime/app/video.c
    runtime/app/pacing.c
    runtime/app/present.c
    runtime/app/redraw.c
    runtime/app/equip.c
    runtime/app/battle.c
    runtime/app/game_fixes.c
    runtime/app/motion.c runtime/app/ys_masks.c
    runtime/app/gpu_draw.c
    runtime/app/ys_engine.c
    runtime/app/ys_windows.c runtime/app/ys_scroll.c runtime/app/ys_screen.c runtime/app/ys_music.c runtime/app/ys_dialog.c runtime/app/ys_intro.c runtime/app/ys_fade.c runtime/app/ys_panel.c runtime/app/ys_reward.c
    runtime/app/ys_features.c
    runtime/app/crop.c
    runtime/app/fade.c
    runtime/app/launcher.c
    runtime/app/launcher_sound.c
    runtime/app/launcher_image.c
    runtime/host/common/host_paths_sdl.c
    ${PLATFORM_HOST_SOURCES})
target_include_directories(pce_app PUBLIC runtime)
target_link_libraries(pce_app PUBLIC pce_core SDL3::SDL3-static ${PLATFORM_HOST_LIBRARIES})
# Launcher: the user's JPG images, decoded with the stb_image bundled in the SDL sources
set_source_files_properties(runtime/app/launcher_image.c PROPERTIES INCLUDE_DIRECTORIES "${sdl3_SOURCE_DIR}/src/video")

# Profile of the USA edition (runtime/profile: the values that come from its disc, review_jp/01_profile_design.md).
# Each executable links exactly one profile; every one that uses runtime/app links this one (review_jp/05, Q1).
# OBJECT libraries (Phase 3B-2): the object goes into each executable as it is, so two profiles in one executable
# fail to link (g_ys_profile defined twice: the editions never mix). As STATIC archives, the linker silently took
# the first one listed (review_jp/04_phase3b_plan.md, 11).
add_library(ys_profile_usa OBJECT runtime/profile/profile_usa.c)
# Profile of the JP edition (Phase 3B-2): identity, BIOS policy and disc fingerprint only, every feature NULL. Built
# with or without the ROMs (plain data); linked by its check and by YsIandII_JP (3B-3, ys_edition below).
add_library(ys_profile_jp OBJECT runtime/profile/profile_jp.c)

# Main program (window), with the interpreter.
add_executable(pce_runtime runtime/main.c)
target_link_libraries(pce_runtime PRIVATE pce_core pce_app pce_input trace_profiler ys_profile_usa SDL3::SDL3-static)

# PCERecomp's trace generator (its tools/trace/pce_trace.c; comparison with the reference emulator) with the
# Ys extension (tools/trace/ys_trace_ext.c: the PC version's options; pce_trace --help).
pce_trace_executable(pce_trace tools/trace/ys_trace_ext.c tools/trace/ys_session_state.c runtime/app/session_state.c runtime/app/savestate.c runtime/app/session_edition.c runtime/app/disc_id.c tools/trace/ys_ram_watch.c tools/trace/ys_dialog_log.c tools/trace/ys_music_log.c tools/trace/ys_fade_log.c tools/trace/ys_intro_log.c runtime/app/ys_intro.c tools/trace/ys_screen_log.c tools/trace/ys_scroll_flow.c tools/trace/ys_windows_flow.c tools/trace/ys_data_flow.c tools/trace/ys_panel_flow.c tools/trace/ys_panel_check.c tools/trace/ys_reward_check.c tools/trace/ys_engine_check.c tools/trace/ys_font_check.c tools/trace/ys_actors.c tools/trace/hud_old.c runtime/app/ys_panel.c runtime/app/ys_fade.c runtime/app/menu_chip.c runtime/app/redraw.c runtime/app/game_fixes.c runtime/app/motion.c runtime/app/ys_masks.c
    runtime/app/equip.c runtime/app/equip_none.c
    runtime/app/gpu_draw.c
    runtime/app/ys_engine.c runtime/app/ys_windows.c runtime/app/ys_scroll.c runtime/app/ys_screen.c runtime/app/ys_music.c runtime/app/ys_dialog.c runtime/app/crop.c runtime/app/fade.c runtime/app/menu_font.c runtime/app/battle.c runtime/app/ys_reward.c)
target_link_libraries(pce_trace PRIVATE ys_profile_usa SDL3::SDL3-static)

# ---- Tests ----
enable_testing()


# Configuration (YsRecomp.ini) and identification of the disc in the chosen folder (error cases with
# altered copies of the user's disc in build/app_output; without the disc, the disc part is skipped).
add_executable(app_tests tests/app/app_tests.c)
target_link_libraries(app_tests PRIVATE pce_app ys_profile_usa)
add_test(NAME app_config COMMAND app_tests config "${CMAKE_BINARY_DIR}/app_output/config")
# Separate volumes (Mednafen balance) and the Geargrafx mix unchanged.
add_test(NAME app_volume COMMAND app_tests volume "${CMAKE_BINARY_DIR}/app_output/volume")
# Options menu (keys, volumes, exit confirmation, images by CRC).
add_test(NAME app_menu COMMAND app_tests menu "${CMAKE_BINARY_DIR}/app_output/menu")
# The options the edition cannot use: grayed with "Off", skipped by the arrow, unchanged by the keys (3B-4).
add_test(NAME app_menu_disabled COMMAND app_tests menuoff "${CMAKE_BINARY_DIR}/app_output/menu_off")
# Save states (3E-3, review_jp/07_savestate_design.md): the file of a slot and the menu's pages (S9). No ROM.
add_test(NAME app_savestate COMMAND app_tests savestate "${CMAKE_BINARY_DIR}/app_output/savestate")
add_test(NAME app_menu_states COMMAND app_tests menustates "${CMAKE_BINARY_DIR}/app_output/menu_states")
add_test(NAME app_video COMMAND app_tests video "${CMAKE_BINARY_DIR}/app_output/video")
# Image options drawn with a software renderer (no window), checked pixel by pixel.
add_test(NAME app_image COMMAND app_tests image "${CMAKE_BINARY_DIR}/app_output/image")
# Border crop (recognition by shape, crops pixel by pixel, on screen by CRC).
add_test(NAME app_crop COMMAND app_tests crop "${CMAKE_BINARY_DIR}/app_output/crop")
# Smooth motion on a fake frame (redraw, sub-pixel positions, constant speed).
add_test(NAME app_redraw COMMAND app_tests redraw)
add_test(NAME app_fade COMMAND app_tests fade)
# Start menu (background, covers, selection, texts, sounds and the sound effects file).
add_test(NAME app_launcher COMMAND app_tests launcher "${CMAKE_BINARY_DIR}/app_output/launcher")
# Controls (keyboard and SDL virtual gamepad, rebinding through the menu, configuration).
add_test(NAME app_input COMMAND app_tests input "${CMAKE_BINARY_DIR}/app_output/input")
add_test(NAME app_disc_id COMMAND app_tests disc "${YS_USA_CUE}"
    "${CMAKE_BINARY_DIR}/app_output/disco")
set_tests_properties(app_disc_id PROPERTIES SKIP_RETURN_CODE 77)
# CD music with the options menu open (console paused) and then resuming where it stopped.
add_test(NAME app_cd_menu_music COMMAND app_tests cdmenu "${YS_USA_CUE}")
set_tests_properties(app_cd_menu_music PROPERTIES SKIP_RETURN_CODE 77)
# Where the program reads its resources and writes the user's data (host layer; the OS policy comes from
# cmake/platform_*.cmake: next to the executable on Windows, Application Support on macOS).
add_test(NAME host_paths COMMAND app_tests paths ${PLATFORM_USER_DIR} "${CMAKE_BINARY_DIR}/app_output/host_paths")
# The JP profile linked alone (no ROM): its identity, BIOS policy (required) and disc are given, every feature part
# is NULL (review_jp/04_phase3b_plan.md, 3B-2) but those confirmed in Phase 3C: fade (3C-5, 06 chapter 11), scroll and
# windows (3C-7, 06 chapter 13), screen (3C-8a, 06 chapter 14), common and engine (3C-8b, 06 chapter 15), panel (3C-8c,
# 06 chapter 16), reward (3C-9, 06 chapter 17), intro and intro_skip (3C-11, 06 chapter 19), dialog
# (3C-12, 06 chapter 20). Label jp
add_executable(profile_check_jp tests/profile/profile_check.c)
target_link_libraries(profile_check_jp PRIVATE ys_profile_jp)
add_test(NAME profile_ysjp COMMAND profile_check_jp jp 1 identity,disc,bios,screen,fade,scroll,windows,common,engine,panel,reward,intro,intro_skip,dialog,launcher_sfx,equip,menu_font,save_states)
set_tests_properties(profile_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "profile_check: OK"
    FAIL_REGULAR_EXPRESSION "FAILED" LABELS jp)


find_program(PYTHON_EXE NAMES python python3)
# The recompiler and the tools read TOML with tomllib (Python 3.11 or later)
if(PYTHON_EXE)
    execute_process(COMMAND "${PYTHON_EXE}" -c "import sys; print('%d.%d' % sys.version_info[:2])"
        OUTPUT_VARIABLE YS_PYTHON_VERSION RESULT_VARIABLE YS_PYTHON_RC OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT YS_PYTHON_RC EQUAL 0 OR YS_PYTHON_VERSION VERSION_LESS 3.11)
        message(FATAL_ERROR "Python 3.11 or later needed (tomllib): ${PYTHON_EXE} gave '${YS_PYTHON_VERSION}'. "
            "Choose another one with -DPYTHON_EXE=...")
    endif()
    # Dependency rules between the layers: common code without OS #ifdefs, host without the game, PCERecomp
    # without the game (review_portability/05_host_layer_design.md, chapter 7)
    add_test(NAME host_layers COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/check_layers.py"
        --pcerecomp "${PCERECOMP_DIR}")
    set_tests_properties(host_layers PROPERTIES PASS_REGULAR_EXPRESSION "check_layers: OK")
    # Phase 3B-7 (M2-4): the edition argument of the tools CMake calls (--help, an unknown edition, the equipment
    # previews refusing jp); no disc, no executable
    add_test(NAME tools_edition_args COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/app/run_tools_edition_test.py")
    set_tests_properties(tools_edition_args PROPERTIES PASS_REGULAR_EXPRESSION "tools_edition_args: OK")
endif()



# Everything that belongs to one edition of the game (disc map, generated C, YsRecomp, ys_trace and the tests on
# its disc): cmake/ys_edition.cmake (review_jp/02_build_layout.md, chapter 2).
ys_edition(ID usa CUE "${YS_USA_CUE}" BIOS "${YS_USA_BIOS}" GAME_DIR "${CMAKE_SOURCE_DIR}/games/ys"
    PROFILE ys_profile_usa EXE YsRecomp DESCRIPTION "YsRecomp - Ys Book I & II for PC" TRACE ys_trace PTRACE pce_trace
    EQUIP generated)
# JP edition (Phase 3B-1): no disc map yet, so only its boot smoke test jp_boot_ysjp (System Card 3.0, a new game
# started). $2C40 = the JP disc's gold (review_jp/03_disc_analysis.md, 6.2), 1000 in a new game
# (review_jp/04_phase3b_plan.md, chapter 9): values read from the JP disc, not the USA edition's.
# Phase 3B-3: its player YsIandII_JP, with the JP profile (its equipment since Phase 3C-14). Phase 3C-1: its disc map
# games/ys_jp/disc.toml, so with the disc and BIOS the player runs the generated C (ys_jp_recomp) and TRACE ys_trace_jp
# (pce_trace with that C and, since Phase 3C-2, only the Ys option --ram-access) runs recomp_lockstep_ysjp; PTRACE is still a future name (B1-3).
ys_edition(ID jp CUE "${YS_JP_CUE}" BIOS "${YS_JP_BIOS}" GAME_DIR "${CMAKE_SOURCE_DIR}/games/ys_jp" SUFFIX _ysjp
    PROFILE ys_profile_jp EXE YsIandII_JP DESCRIPTION "YsIandII_JP - Ys I & II (Japan) for PC" TRACE ys_trace_jp
    PTRACE pce_trace_jp EQUIP generated EQUIP_SESSION "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261222_220805.txt"
    BOOT_INPUT "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt" BOOT_FRAMES 6000 BOOT_RAM16 0x2C40=1000
    # Phase 3B-4: the features its profile keeps off (every part but identity, bios and disc is NULL), with the first
    # missing part of each (runtime/app/ys_features.c); the disc check is not here (the disc part is given)
    # Phase 3C-5: smooth fades on (the fade part, review_jp/06_phase3c_plan.md chapter 11)
    # Phase 3C-8a: the screen part on, so crop's first missing part is the panel
    # Phase 3C-8b: the engine and common parts on: smooth motion works, enemy bars wait for the panel (06 chapter 15)
    # Phase 3C-8c: the panel part on: crop and enemy bars work (06 chapter 16)
    # Phase 3C-9: the reward part on: reward popups work (06 chapter 17)
    # Phase 3C-12: the dialog part on: instant dialog works, off by default (06 chapter 20)
    # Phase 3C-13: the launcher_sfx part on: the launcher and the options menu have Ys's effects (06 chapter 21)
    # Phase 3C-14: the equip part on: visual equipment works, except on the ice floors (06 chapter 22)
    # 3D: the menu_font part on: the menu, the launcher and the HUD have the game's font (06 chapter 23)
    FEATURES_OFF "CD track switch fix=music"
    # Phase 3B-6 (B5-6): what the PC side does without an option and the profile keeps off (not counted in the 12).
    # Phase 3C-11: the intro and intro_skip parts turn on "intro skip" and "options menu closed during the opening"
    # (06 chapter 19)
    BEHAVIOURS_OFF
    # Phase 3B-8 (B6-3): the image fixes that run without an option. Phase 3C-7: the windows and scroll parts turn on
    # the torn window fix, the late scroll split fix and the item window in front of the portrait (06 chapter 13);
    # Phase 3C-8b: the engine and common parts turn on the late frame fix (06 chapter 15)
    # Phase 3C-6: the border and the panel darken with the game's fade only on the framed screen (the screen part);
    # Phase 3C-8a: on with the screen part, but Ys II's program is not confirmed (06 chapter 14)
    "Ys II framed screen=screen.game2_program"
    # Phase 3C-14: the ice floors were not seen on the JP disc (06 chapter 22)
    "equipment on the ice=equip.ice_pal"
    # Phase 3B-6: the USA disc is refused by the JP player (app_disc_other_ysjp; 77 without it)
    OTHER_CUE "${YS_USA_CUE}")

# Phase 3C-2: the JP RAM addresses checked by running both editions (review_jp/06_phase3c_plan.md, chapter 8).
# ram_opcodes_table: the opcode table of --ram-access (tools/trace/ys_ram_opcodes.h) equal to PCERecomp's opcodes.py.
# ram_match_ysjp: --ram-access on both editions and tools/trace/ram_match.py (games/ys_jp/ram_check.txt); the
# addresses that came out [C] on 2026-12-18 must stay [C] (the profile will be built on them). Label jp.
if(PYTHON_EXE)
    add_test(NAME ram_opcodes_table COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/gen_ram_opcodes.py" --check)
    set_tests_properties(ram_opcodes_table PROPERTIES PASS_REGULAR_EXPRESSION "ram_opcodes_table: OK")
    if(TARGET ys_trace AND TARGET ys_trace_jp)
        add_test(NAME ram_match_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_ram_match_test.py"
            $<TARGET_FILE:ys_trace> "${YS_USA_CUE}" "${YS_USA_BIOS}" $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}"
            "${YS_JP_BIOS}" "${CMAKE_BINARY_DIR}/ram_match"
            --expect-c 2F78 2C41 2C42 2EBF 2E4A 2E74 2EB6 2FB8 2FF8 3038 2C2F 2C30 2C33 2C34 2C35 2C36 2C3B 2C3C 2C49
            2C52 2C55 2C56 2C57 2C71 2C72 2C73 203F 2043 33C6 33C7 2736 2ADF 2B3F 2BCF 203A)
        set_tests_properties(ram_match_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "ram_match_test: OK"
            SKIP_RETURN_CODE 77 LABELS jp)
    endif()
endif()

# Phase 3C-4: the CD music under the options menu reads no profile part (runtime/main.c, menu_music_feed), so it works
# in the JP edition too: the same check as app_cd_menu_music on the JP disc's audio tracks (77 without it). Label jp.
add_test(NAME app_cd_menu_music_ysjp COMMAND app_tests cdmenu "${YS_JP_CUE}")
set_tests_properties(app_cd_menu_music_ysjp PROPERTIES SKIP_RETURN_CODE 77 LABELS jp)

# Phase 3C-5: the fade part of the JP profile (review_jp/06_phase3c_plan.md chapter 11). fade_log_ysjp: --fade-log on the
# boot script; the shown colors' address in the profile must be where the callers of the fade routine write and where the
# BIOS copies the VCE colors from (data flow), and the map fade steps at the frames of the JP run. Label jp.
if(PYTHON_EXE AND TARGET ys_trace_jp)
    add_test(NAME fade_log_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_fade_log_test.py"
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}" "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt" 6000
        "${CMAKE_BINARY_DIR}/fade_log_ysjp" --steps 63 665 4457)
    set_tests_properties(fade_log_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "fade_log_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()

# Phase 3C-7: the scroll and windows parts of the JP profile (review_jp/06_phase3c_plan.md chapter 13). On the boot
# script, the RAM they name must predict what the game sets: the VDC's BXR, BYR and CR (scroll_flow_ysjp), the game's
# window counter and stack and the map cells it writes for each window (windows_flow_ysjp). Counts from the JP run. Label jp.
if(PYTHON_EXE AND TARGET ys_trace_jp)
    add_test(NAME scroll_flow_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_layout_flow_test.py" --scroll
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}" "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt" 6000
        "${CMAKE_BINARY_DIR}/scroll_flow_ysjp" --counts 1770 1572 231 3574)
    set_tests_properties(scroll_flow_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "scroll_flow_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
    add_test(NAME windows_flow_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_layout_flow_test.py" --windows
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}" "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt" 6000
        "${CMAKE_BINARY_DIR}/windows_flow_ysjp" --counts 3 2 289 3 1 1)
    set_tests_properties(windows_flow_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "windows_flow_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()

# Phase 3C-8a: the screen part of the JP profile (review_jp/06_phase3c_plan.md chapter 14). screen_log_ysjp: --screen-log
# on the boot script; the loader starts the title menu ($04), the start of Ys I ($28) and the game ($08) at the frames of the
# JP run, and every frame of the game program has the border shape of the fixed geometry (YS_IMG_*) or is black. The
# load screen ($01) is not in the boot script (the user's recording, 06 14.3). Label jp.
if(PYTHON_EXE AND TARGET ys_trace_jp)
    add_test(NAME screen_log_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_screen_log_test.py"
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}" "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt" 6000
        "${CMAKE_BINARY_DIR}/screen_log_ysjp" --programs 04@362 28@3056 08@4003 --geometry 1998 1781 0 0)
    set_tests_properties(screen_log_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "screen_log_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
    # Phase 3C-8b (chapter 15): the load screen ($01) on the user's recording (games/ys_jp/sessions, from its save):
    # every frame of the load program has the border shape or is black, except the 4 frames where the game erases it
    # right before the next program (the USA edition does the same: windows_ys1). Label jp.
    add_test(NAME screen_log_load_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_screen_log_test.py"
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt" 2900 "${CMAKE_BINARY_DIR}/screen_log_load_ysjp"
        --bram "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.brm"
        --programs 04@382 01@2083 28@2831 --geometry 0 0 748 605 --load-without 4 2826 2829)
    set_tests_properties(screen_log_load_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "screen_log_test: OK"
        SKIP_RETURN_CODE 77 LABELS jp)
endif()

# Phase 3C-8b: the engine and common parts of the JP profile (review_jp/06_phase3c_plan.md chapter 15). engine_flow_ysjp:
# --data-flow and --engine-check on the user's recording (fights and kills) and, as the control of the method, on a USA
# recording with fights: tools/trace/engine_flow.py must find each edition's profile values (walkers' speed, unit, mask,
# HP and max HP, front cells, 48 walkers) from what the game does with them, and the sprite list built from the hooks
# must equal the VDC's table in every frame, with every walker step and HP as the values say. Label jp.
if(PYTHON_EXE AND TARGET ys_trace AND TARGET ys_trace_jp)
    add_test(NAME engine_flow_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_engine_flow_test.py"
        $<TARGET_FILE:ys_trace> "${YS_USA_CUE}" "${YS_USA_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys/sessions/session_20261017_153505.txt"
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt" "${CMAKE_BINARY_DIR}/engine_flow_ysjp"
        --usa-anchors 2ADF 2BCF 2736 2ABB 2C52
        --usa-expect speed=2A66 unit=2092 mask=2B9F hp=2A36 hpmax=28E6 front_base=205F front_count=205D
            front_attr=2052 walkers=30
        --jp-anchors 2ADE 2BCE 2736 2ABB 2C51
        --jp-expect speed=2A66 unit=2092 mask=2B9E hp=2A36 hpmax=28E6 front_base=205F front_count=205D
            front_attr=2052 walkers=30
        --jp-counts 38917 158023 99612)
    set_tests_properties(engine_flow_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "engine_flow_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()
# Phase 3C-8c: the panel part of the JP profile (review_jp/06_phase3c_plan.md chapter 16). panel_flow_ysjp: --panel-flow,
# --data-flow and --panel-check on the user's recording and, as the control of the method, on a USA recording:
# tools/trace/panel_flow.py must find each edition's profile values (next level, max H.P and the panel's tiles) from what
# the game writes on the panel, with GOLD, EXP and H.P as anchors, and the HUD read with the profile must show the NEXT
# and the player's bar the RAM gives in every frame. The labels of the run are Ys I's (no M.P: the JP tile_m stays
# UNKNOWN, and the USA label range found ends at 265). Label jp.
if(PYTHON_EXE AND TARGET ys_trace AND TARGET ys_trace_jp)
    add_test(NAME panel_flow_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_panel_flow_test.py"
        $<TARGET_FILE:ys_trace> "${YS_USA_CUE}" "${YS_USA_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys/sessions/session_20261017_153505.txt"
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt" "${CMAKE_BINARY_DIR}/panel_flow_ysjp"
        --usa-anchors 2C41 2ABB 2C43 2C30-2C4F,2ABB-2ABD,3660-3670
        --usa-expect next_level_addr=2C4A hp_max_addr=2C48 tile_blank=256 tile_label_first=257 tile_label_last=265 tile_h=257 tile_e=260 tile_g=262
            tile_digit_first=449 tile_digit_last=460 tile_slash=460 tile_bar_side=282 tile_bar_yellow=506 tile_bar_red=507
        --jp-anchors 2C40 2ABB 2C42 2C30-2C4F,2ABB-2ABD,3660-3670
        --jp-expect next_level_addr=2C49 hp_max_addr=2C47 tile_blank=256 tile_label_first=257 tile_label_last=265 tile_h=257 tile_e=260 tile_g=262
            tile_digit_first=449 tile_digit_last=460 tile_slash=460 tile_bar_side=282 tile_bar_yellow=506 tile_bar_red=507
        --jp-counts 38918 38918 766)
    set_tests_properties(panel_flow_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "panel_flow_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()
# Phase 3C-9: the reward part of the JP profile (review_jp/06_phase3c_plan.md chapter 17). reward_check_ysjp:
# --reward-check on the user's whole recording (47 kills: the walker at $2022 is the only one whose HP reached 0 in the
# kill's frame, GOLD and EXP stored as the hooks read them), the same on the USA recording of battle_ys2 as the control
# (5 kills), and the JP recording's first 30000 frames reading the walker at $2023 (must fail in every kill). Label jp.
if(PYTHON_EXE AND TARGET ys_trace AND TARGET ys_trace_jp)
    add_test(NAME reward_check_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_reward_check_test.py"
        $<TARGET_FILE:ys_trace> "${YS_USA_CUE}" "${CMAKE_SOURCE_DIR}/games/ys/sessions/session_20261024_084643.txt" 8300
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt" "${CMAKE_BINARY_DIR}/reward_check_ysjp"
        --kills-usa 5 --kills-jp 47 --wrong 2023 30000)
    set_tests_properties(reward_check_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "reward_check_test: OK"
        SKIP_RETURN_CODE 77 LABELS jp)
endif()
# 3D: the menu_font part of the JP profile (review_jp/06_phase3c_plan.md chapter 23). menu_font_ysjp: --font-check on the
# user's recording session_20261222_220805 (the font copied as the player does, and the menu's words and the H.P numbers
# the game writes with its tiles), the same on a USA recording as the control, and the JP recording reading the tiles 1
# further (the font must never be found). Label jp.
if(PYTHON_EXE AND TARGET ys_trace AND TARGET ys_trace_jp)
    add_test(NAME menu_font_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_font_check_test.py"
        $<TARGET_FILE:ys_trace> "${YS_USA_CUE}" "${CMAKE_SOURCE_DIR}/games/ys/sessions/session_20261024_084643.txt" 8300
        $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261222_220805.txt" "${CMAKE_BINARY_DIR}/menu_font_ysjp")
    set_tests_properties(menu_font_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "font_check_test: OK"
        SKIP_RETURN_CODE 77 LABELS jp)
endif()
# Phase 3C-10: the options menu's chip music on the JP disc (review_jp/06_phase3c_plan.md chapter 18). The menu copy runs
# the BIOS's own driver step (the psg_driver entry, $E0E1: $E6CF in System Card 3.0; before, always $E6E8, which made the
# background vanish after Resume, 06 13.8 report 2). The user's recording with seven "# menu" lines, replayed with and
# without them: the console image at frame 16800 is the same, and the JP player's image at 16790 keeps its background.
if(PYTHON_EXE AND TARGET YsIandII_JP AND TARGET ys_trace_jp)
    add_test(NAME app_menu_chip_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/app/run_menu_chip_jp_test.py"
        $<TARGET_FILE:YsIandII_JP> $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261220_180750.txt" 16800 100000
        "${CMAKE_BINARY_DIR}/app_output/menu_chip_ysjp")
    set_tests_properties(app_menu_chip_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "menu_chip_jp_test: OK"
        SKIP_RETURN_CODE 77 LABELS jp)
endif()
# Phase 3C-12: the dialog part of the JP profile (review_jp/06_phase3c_plan.md chapter 20). dialog_ysjp: the same check as
# dialog_ys on the user's JP recording (the slow text at the start of Ys I, frames 6507-7522): waits per letter as
# recorded; with "# dialog 0 1", none, the lockstep equal; YsIandII_JP writes the configured option into the session. Label jp.
if(PYTHON_EXE AND TARGET ys_trace_jp AND TARGET YsIandII_JP)
    add_test(NAME dialog_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_dialog_test.py"
        $<TARGET_FILE:ys_trace_jp> $<TARGET_FILE:YsIandII_JP> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt" 7600 "${CMAKE_BINARY_DIR}/dialog_ysjp"
        --name dialog_ysjp --bram "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.brm")
    set_tests_properties(dialog_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "dialog_ysjp: OK" SKIP_RETURN_CODE 77 LABELS jp)
endif()

# Phase 3D-2: the JP disc against Geargrafx and the recorded JP sessions (review_jp/06_phase3c_plan.md chapter 24), as
# trace_ys_* and session_ys_*. trace_*_ysjp: every CPU instruction of the System Card 3.0 boot (3 million) and of the
# disc load after RUN (8 million from frame 299). session_*_ysjp: the image of every frame and all of the sound, on the
# boot script (new game) and on the user's whole recordings (fight: Ys I's start and the first fights; menu: seven
# options menus, whose "# menu" lines are left out, check_session.without_menu; equip: shop, equipment, GAME OVER).
# recomp_lockstep_*_ysjp: the generated C against the interpreter on the same recordings, "# menu" included. pce_trace
# with no Ys option reads no profile. Label jp.
if(PYTHON_EXE)
    add_test(NAME trace_boot_ysjp COMMAND ${PYTHON_EXE} "${PCERECOMP_DIR}/tools/trace/run_trace_test.py" "${GG_TRACE}"
        $<TARGET_FILE:pce_trace> "${YS_JP_CUE}" 3000000 "${CMAKE_BINARY_DIR}/ys_jp_output"
        --bios "${YS_JP_BIOS}" --name boot)
    add_test(NAME trace_run_ysjp COMMAND ${PYTHON_EXE} "${PCERECOMP_DIR}/tools/trace/run_trace_test.py" "${GG_TRACE}"
        $<TARGET_FILE:pce_trace> "${YS_JP_CUE}" 8000000 "${CMAKE_BINARY_DIR}/ys_jp_output"
        --bios "${YS_JP_BIOS}" --input "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt" --from-frame 299 --name run)
    add_test(NAME session_boot_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_session_test.py"
        "${GG_TRACE}" $<TARGET_FILE:pce_trace> "${YS_JP_CUE}" "${CMAKE_BINARY_DIR}/ys_jp_output/session_boot" 6000
        --bios "${YS_JP_BIOS}" --input "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt")
    set_tests_properties(trace_boot_ysjp trace_run_ysjp session_boot_ysjp PROPERTIES SKIP_RETURN_CODE 77 PROCESSORS 2
        LABELS jp)
    foreach(s "fight|20261218_161957|43200" "menu|20261220_180750|18200" "equip|20261222_220805|19074")
        string(REPLACE "|" ";" s "${s}")
        list(GET s 0 name)
        list(GET s 2 frames)
        list(GET s 1 session)
        set(session "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_${session}")
        add_test(NAME session_${name}_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_session_test.py"
            "${GG_TRACE}" $<TARGET_FILE:pce_trace> "${YS_JP_CUE}" "${CMAKE_BINARY_DIR}/ys_jp_output/session_${name}"
            ${frames} --bios "${YS_JP_BIOS}" --input "${session}.txt" --bram "${session}.brm")
        set_tests_properties(session_${name}_ysjp PROPERTIES SKIP_RETURN_CODE 77 PROCESSORS 2 LABELS jp)
        if(TARGET ys_trace_jp)
            add_test(NAME recomp_lockstep_${name}_ysjp COMMAND ys_trace_jp --frame --lockstep --input "${session}.txt"
                --bram "${session}.brm" --bios "${YS_JP_BIOS}" "${YS_JP_CUE}" ${frames}
                "${CMAKE_BINARY_DIR}/recomp_jp/lockstep_${name}.ppm")
            set_tests_properties(recomp_lockstep_${name}_ysjp PROPERTIES
                PASS_REGULAR_EXPRESSION "LOCKSTEP OK: [0-9]+ instructions and ${frames} frames" LABELS jp)
        endif()
    endforeach()
endif()

# Phase 3C-14: the equip part of the JP profile (review_jp/06_phase3c_plan.md chapter 22), on the user's recording with the
# 1st sword and shield equipped: --equip-check (the hero's drawings against the 36 frames from the disc and the slots;
# the slots one byte further must fail) and the JP player's image with and without visual_equipment. The C drawing on
# those frames: equip_c_ysjp (cmake/ys_edition.cmake). Label jp.
if(PYTHON_EXE AND TARGET ys_trace_jp AND TARGET YsIandII_JP)
    add_test(NAME equip_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/app/run_equip_jp_test.py"
        $<TARGET_FILE:YsIandII_JP> $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}" "${YS_JP_BIOS}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261222_220805.txt" 19074 18000 200
        "${CMAKE_BINARY_DIR}/app_output/equip_ysjp")
    set_tests_properties(equip_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "equip_jp_test: OK" SKIP_RETURN_CODE 77
        PROCESSORS 3 LABELS jp)
endif()

# Phase 3C-13: the effect numbers of the JP profile's launcher_sfx (review_jp/06_phase3c_plan.md chapter 21), from the
# user's recording: the presses that move a menu's cursor (the load menu, a shop) ask the driver for $13, the ones that
# confirm for $12. That the hidden console takes them from the disc with the real BIOS: app_launcher_ysjp. Label jp.
if(PYTHON_EXE AND TARGET ys_trace_jp)
    add_test(NAME sfx_numbers_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_sfx_numbers_test.py"
        $<TARGET_FILE:ys_trace_jp> "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.brm" "${YS_JP_CUE}" "${YS_JP_BIOS}" 11700
        2456:I=12 2590:I=12 2656:UP=13 11402:UP=13 11528:UP=13 11551:UP=13 11594:I=12)
    set_tests_properties(sfx_numbers_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "sfx_numbers_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()

# Phase 3C-11: the intro and intro_skip parts of the JP profile (review_jp/06_phase3c_plan.md chapter 19). intro_log_ysjp:
# --intro-log on the boot script: the script's only screen fade ($4C59, the copyright, frame 657), the screens and the main
# menu app/ys_intro.c reports from the profile, the 1st frame the game takes RUN; the USA disc (no BIOS) as the control
# (its four fades, the screens of app_intro_ys). app_intro_ysjp: "Skip intro" in YsIandII_JP presses RUN on the System
# Card screen, the copyright and before the goddess and stops on the main menu (frame 918), the same game as a session
# with those presses; screen by screen, the System Card screen is the player's; the options menu stays closed there and
# during the intro. --turbo, nothing timed. Label jp.
if(PYTHON_EXE AND TARGET ys_trace AND TARGET ys_trace_jp)
    add_test(NAME intro_log_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/trace/run_intro_log_test.py"
        --case usa $<TARGET_FILE:ys_trace> 2400 "fades=$4C4A(02)@245,$4C6D(01)@474,$4CB0(04)@811,$4D3D(FF)@1619"
        first=61 nec=245 logo=474 copyright=1619 menu=-1 accepted=1459 -- "${YS_USA_CUE}"
        --case jp $<TARGET_FILE:ys_trace_jp> 3000 "fades=$4C59(FF)@657" first=362 nec=-1 logo=-1 copyright=657
        menu=2923 accepted=495 -- --input "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt" --bios "${YS_JP_BIOS}"
        "${YS_JP_CUE}")
    set_tests_properties(intro_log_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "intro_log_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()
if(PYTHON_EXE AND TARGET YsIandII_JP)
    add_test(NAME app_intro_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/app/run_intro_bios_test.py"
        $<TARGET_FILE:YsIandII_JP> "${YS_JP_BIOS}" "${YS_JP_CUE}" "${CMAKE_SOURCE_DIR}/tests/input/ys_jp_boot.txt"
        "${CMAKE_BINARY_DIR}/app_output/intro_ysjp")
    set_tests_properties(app_intro_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "intro_bios_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()
# Phase 3C-8c: the border crop and the enemy health bars in the JP player (06 chapter 16). "frame" and "fill" give the same
# game; the "frame" image at frame 8000 equals the USA player's at frame 15000 of a USA recording (the same panel numbers)
# outside the map (rows 73-479, columns 43-834 of the 878x726 image): the border and the panel are the USA's, nothing of
# the frame's top shows below the panel (06 13.8, report 1). The whole recording in "fill" with smooth motion draws the
# enemy bars (the summary's "Enemy HP bars" line) and, Phase 3C-9 (06 chapter 17), a reward popup for each of the 47
# kill rewards the game paid (the summary's "Reward popups" line; the kills of reward_check_ysjp). --turbo; counts what
# the window drew: alone (TESTS_TEMPO_REAL).
if(PYTHON_EXE AND TARGET YsIandII_JP AND TARGET YsRecomp)
    add_test(NAME app_crop_ysjp COMMAND ${CMAKE_COMMAND} -E env "PCE_USER_DIR=${CMAKE_BINARY_DIR}/app_output/user_crop_jp"
        ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/app/run_crop_jp_test.py" $<TARGET_FILE:YsIandII_JP> "${YS_JP_CUE}"
        "${YS_JP_BIOS}" "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt" 8000
        $<TARGET_FILE:YsRecomp> "${YS_USA_CUE}" "${CMAKE_SOURCE_DIR}/games/ys/sessions/session_20261017_153505.txt" 15000
        "${CMAKE_BINARY_DIR}/app_output/crop_ysjp" --map 73 479 43 834 --min-bars 1000 --popups 47)
    set_tests_properties(app_crop_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "crop_jp_test: OK" SKIP_RETURN_CODE 77
        LABELS jp)
endif()
# Phase 3C-8b: smooth motion in the JP player (as app_rhythm_sewer_ys): on the user's recording, in real time, Adol walks
# at the rhythm of 1.6 pixels per frame in every walking frame of 7416-8999 (normal walking, unit 16), with no stop
# midway. Real time, alone (TESTS_TEMPO_REAL). Label jp.
if(PYTHON_EXE AND TARGET YsIandII_JP)
    add_test(NAME app_rhythm_ysjp COMMAND ${CMAKE_COMMAND} -E env "PCE_USER_DIR=${CMAKE_BINARY_DIR}/app_output/user_jp"
        ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/app/run_walk_rhythm_test.py" $<TARGET_FILE:YsIandII_JP> "${YS_JP_CUE}"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.txt"
        "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions/session_20261218_161957.brm" 7416 9000 250 1.6
        "${CMAKE_BINARY_DIR}/app_output/rhythm_ysjp" "${YS_JP_BIOS}")
    set_tests_properties(app_rhythm_ysjp PROPERTIES SKIP_RETURN_CODE 77 LABELS jp)
endif()

# Phase 3E-2 (review_jp/07_savestate_design.md chapters 6 and 10): save states through a file, on both editions. The state
# taken at each point of a recording goes on like the recording itself (image, sound and the whole console state), in
# another console and back in the same one. The points include the CD in the middle of a read (scsi=4), a voice playing
# (adpcm=1), the options menu's music ("# menu", 2699) and, in the first one, the instant dialog turned on in the middle.
# USA with the BIOS in C, one point with the next image half drawn (2672, drawn=+), and controls with a wrong section, that must
# not go on the same. state_lockstep_*: from the state, the generated C against the interpreter.
set(YS_STATE_TEST "${CMAKE_SOURCE_DIR}/tools/trace/run_state_test.py")
if(PYTHON_EXE AND TARGET ys_trace_jp)
    set(jp_sessions "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions")
    add_test(NAME state_fight_ysjp COMMAND ${PYTHON_EXE} "${YS_STATE_TEST}" $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}"
        "${jp_sessions}/session_20261218_161957.txt" 13800 "${CMAKE_BINARY_DIR}/state/fight_ysjp" --bios "${YS_JP_BIOS}"
        --line "# dialog 6515 1" --points 340,518,2100,3200,3510,4100,4357,6400,6520,7294,9000,11000,13500
        --expect 340:scsi=4 --expect 3200:adpcm=1 --expect 4100:scsi=4 --expect 4357:scsi=3)
    add_test(NAME state_menu_ysjp COMMAND ${PYTHON_EXE} "${YS_STATE_TEST}" $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}"
        "${jp_sessions}/session_20261220_180750.txt" 13500 "${CMAKE_BINARY_DIR}/state/menu_ysjp" --bios "${YS_JP_BIOS}"
        --points 98,110,300,1000,1900,2250,2600,2699,3200,3455,9967,13247
        --expect 98:scsi=3 --expect 110:scsi=4 --expect 1900:adpcm=1 --expect 3200:scsi=4)
    add_test(NAME state_equip_ysjp COMMAND ${PYTHON_EXE} "${YS_STATE_TEST}" $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}"
        "${jp_sessions}/session_20261222_220805.txt" 13300 "${CMAKE_BINARY_DIR}/state/equip_ysjp" --bios "${YS_JP_BIOS}"
        --points 90,300,1000,1550,1650,1825,2000,3000,5000,7000,9000,11000,12240,12255,12420,13000
        --expect 90:scsi=4 --expect 1000:scsi=4 --expect 1825:scsi=7 --expect 12240:scsi=4 --expect 12255:scsi=3)
    add_test(NAME state_lockstep_ysjp COMMAND ${PYTHON_EXE} "${YS_STATE_TEST}" $<TARGET_FILE:ys_trace_jp> "${YS_JP_CUE}"
        "${jp_sessions}/session_20261218_161957.txt" 7900 "${CMAKE_BINARY_DIR}/state/lockstep_ysjp" --bios "${YS_JP_BIOS}"
        --lockstep --line "# dialog 6515 1" --points 340,2100,3200,4100,4357,6400,6520,7600
        --expect 3200:adpcm=1 --expect 4100:scsi=4)
    set_tests_properties(state_fight_ysjp state_menu_ysjp state_equip_ysjp state_lockstep_ysjp PROPERTIES
        SKIP_RETURN_CODE 77 PROCESSORS 2 LABELS jp)
endif()
if(PYTHON_EXE AND TARGET ys_trace)
    set(usa_sessions "${CMAKE_SOURCE_DIR}/games/ys/sessions")
    add_test(NAME state_save_ys COMMAND ${PYTHON_EXE} "${YS_STATE_TEST}" $<TARGET_FILE:ys_trace> "${YS_USA_CUE}"
        "${usa_sessions}/session_20261018_184410.txt" 4348 "${CMAKE_BINARY_DIR}/state/save_ys"
        --points 62,150,1000,2100,2672,2700,2874,3100,3335,3400,4090 --break-from 1000 --break 2672:VCE --break 2672:PSG
        --expect 2100:scsi=4 --expect 2672:drawn=+ --expect 2874:scsi=7 --expect 3335:scsi=3)
    add_test(NAME state_voice_ys COMMAND ${PYTHON_EXE} "${YS_STATE_TEST}" $<TARGET_FILE:ys_trace> "${YS_USA_CUE}"
        "${usa_sessions}/session_20261022_193936.txt" 9700 "${CMAKE_BINARY_DIR}/state/voice_ys"
        --points 1500,2690,3097,6000,9051,9100,9300 --break-from 1500 --break 9100:SCSI --break 9300:ADPC
        --expect 9051:scsi=3 --expect 9100:scsi=4 --expect 9300:adpcm=1)
    add_test(NAME state_lockstep_ys COMMAND ${PYTHON_EXE} "${YS_STATE_TEST}" $<TARGET_FILE:ys_trace> "${YS_USA_CUE}"
        "${usa_sessions}/session_20261018_184410.txt" 4348 "${CMAKE_BINARY_DIR}/state/lockstep_ys"
        --lockstep --points 150,2100,2672,2874,3100,3335,4090 --expect 2100:scsi=4 --expect 2672:drawn=+)
    set_tests_properties(state_save_ys state_voice_ys state_lockstep_ys PROPERTIES
        SKIP_RETURN_CODE 77 PROCESSORS 2 LABELS usa)
endif()

# Phase 3E-3 (review_jp/07_savestate_design.md, S7 and S8): save states in the player. S7 (app_state_*_ysjp): saving,
# quitting, starting again and loading goes on with the same images and ends with the same console; POINT:N = until which
# image the smooth motion may differ (measured, 07 chapter 11). S8 (app_state_bram_ysjp): loading a state from before the
# game's own save (written on frame 13485) keeps the newer save, and requests wait
# while the game has it open (frame 13441) or are refused after 60 frames. S10 (app_state_split_ysjp, Phase 3E-4): a load
# while recording starts another recording, and every one of them can be replayed. Label jp.
if(PYTHON_EXE AND TARGET YsIandII_JP)
    set(YS_STATE_APP ${CMAKE_COMMAND} -E env "PCE_USER_DIR=${CMAKE_BINARY_DIR}/app_output/user_state_jp" ${PYTHON_EXE}
        "${CMAKE_SOURCE_DIR}/tools/app/run_state_app_test.py")
    set(state_args $<TARGET_FILE:YsIandII_JP> "${YS_JP_CUE}" "${YS_JP_BIOS}")
    set(jp_sessions "${CMAKE_SOURCE_DIR}/games/ys_jp/sessions")
    add_test(NAME app_state_fight_ysjp COMMAND ${YS_STATE_APP} go_on ${state_args}
        "${jp_sessions}/session_20261218_161957.txt" 7450:2:1,8300:2:1 "${CMAKE_BINARY_DIR}/app_output/state_fight_ysjp")
    add_test(NAME app_state_fade_ysjp COMMAND ${YS_STATE_APP} go_on ${state_args}
        "${jp_sessions}/session_20261218_161957.txt" 3510:0,4100:0,4357:127
        "${CMAKE_BINARY_DIR}/app_output/state_fade_ysjp")
    add_test(NAME app_state_menu_ysjp COMMAND ${YS_STATE_APP} go_on ${state_args}
        "${jp_sessions}/session_20261220_180750.txt" 2100:0,2600:0,3455:134
        "${CMAKE_BINARY_DIR}/app_output/state_menu_ysjp")
    add_test(NAME app_state_equip_ysjp COMMAND ${YS_STATE_APP} go_on ${state_args}
        "${jp_sessions}/session_20261222_220805.txt" 1825:0,3000:7,5000:1
        "${CMAKE_BINARY_DIR}/app_output/state_equip_ysjp")
    add_test(NAME app_state_bram_ysjp COMMAND ${YS_STATE_APP} bram ${state_args}
        "${jp_sessions}/session_20261222_220805.txt" 13430 13441 13500 "${CMAKE_BINARY_DIR}/app_output/state_bram_ysjp")
    # S11 (app_session_state_ysjp): a session that starts from a state is refused without its file. No ROM.
    add_test(NAME app_session_state_ysjp COMMAND ${PYTHON_EXE} "${CMAKE_SOURCE_DIR}/tools/app/run_session_state_test.py"
        $<TARGET_FILE:YsIandII_JP> $<TARGET_FILE:pce_trace> "${CMAKE_BINARY_DIR}/app_output/session_state_jp")
    set_tests_properties(app_session_state_ysjp PROPERTIES PASS_REGULAR_EXPRESSION "session_state_test: OK" LABELS jp)
    if(TARGET ys_trace_jp)
        add_test(NAME app_state_split_ysjp COMMAND ${YS_STATE_APP} split ${state_args}
            "${jp_sessions}/session_20261220_180750.txt" 2650 "${CMAKE_BINARY_DIR}/app_output/state_split_ysjp"
            --trace $<TARGET_FILE:ys_trace_jp>)
        set_tests_properties(app_state_split_ysjp PROPERTIES
            PASS_REGULAR_EXPRESSION "state_app_test: OK" FAIL_REGULAR_EXPRESSION "FAILED" SKIP_RETURN_CODE 77 PROCESSORS 2
            LABELS jp)
    endif()
    set_tests_properties(app_state_fight_ysjp app_state_fade_ysjp app_state_menu_ysjp app_state_equip_ysjp app_state_bram_ysjp
        PROPERTIES
        PASS_REGULAR_EXPRESSION "state_app_test: OK" FAIL_REGULAR_EXPRESSION "FAILED" SKIP_RETURN_CODE 77 PROCESSORS 2
        LABELS jp)
endif()

# ---- Test groups (LABELS) ----
# quick:    ~20 s; run on every change (.\build.ps1 -Test)
# console:  simulated console (CPU, video, sound, CD, BIOS in C) against Geargrafx/the real BIOS
# recomp:   recompiled code against the interpreter (lockstep), performance and window options in the game
# package:  the player package (.\build.ps1 -Package)
# history:  old bugs checked in long sessions (smooth motion, crop, sound); outside
#           -TestAll, run with .\build.ps1 -TestHist when touching those parts and before large milestones
# The full suite (.\build.ps1 -TestAll, everything except history) runs in parallel before committing milestones that
# touch the console or the recompiler. Tests of the same session run together in a single run.
set(TESTS_QUICK app_config app_volume app_menu app_video app_image app_crop
    app_redraw app_fade app_input app_disc_id app_cd_menu_music app_start_ys nobios_ys app_launcher equip_c_ys
    app_mark_ys host_layers host_paths profile_ysjp app_version_ysjp app_bios_required_ysjp app_bios_flow_ysjp
    app_menu_disabled app_savestate app_menu_states app_features_ys app_features_ysjp app_disc_ysjp app_session_ysjp app_session_state_ysjp tools_edition_args
    app_start_ysjp ram_opcodes_table app_cd_menu_music_ysjp equip_c_ysjp)
set(TESTS_CONSOLE trace_ys_boot trace_ys_run session_ys_boot session_ys_game session_ys_save fade_ys
    coverage_ys bios_c_ys hle_timing_ys nobios_cabin_ys equip_preview_ys equip_ice_preview_ys game_windows_ys windows_ys1 windows_crop_ys
    panel_ys jp_boot_ysjp app_boot_ysjp app_bios_player_ysjp app_disc_other_ysjp ram_match_ysjp fade_log_ysjp
    scroll_flow_ysjp windows_flow_ysjp screen_log_ysjp screen_log_load_ysjp engine_flow_ysjp panel_flow_ysjp reward_check_ysjp app_menu_chip_ysjp
    intro_log_ysjp app_intro_ysjp sfx_numbers_ysjp equip_ysjp menu_font_ysjp
    trace_boot_ysjp trace_run_ysjp session_boot_ysjp session_fight_ysjp session_menu_ysjp session_equip_ysjp
    state_fight_ysjp state_menu_ysjp state_equip_ysjp state_save_ys state_voice_ys
    app_state_fight_ysjp app_state_fade_ysjp app_state_menu_ysjp app_state_equip_ysjp app_state_bram_ysjp
    app_state_split_ysjp)
set(TESTS_RECOMP recomp_disc_ys recomp_lockstep_ys recomp_lockstep_ys_nobios dialog_ys dialog_ysjp app_menu_ys app_intro_ys app_menu_intro_ys perf_ys torn_window_ys save_window_ring_ys hud_save_ys hud_save_ys2
    app_crop_ys app_torn_window_ys app_load_no_border_ys layout_switches_ys app_rhythm_sewer_ys rhythm_cave_ys equipment_ys actors_ys actors_ys1 motion_fast_ys
    motion_cave_fast_ys gpu_roof_ys motion_edge_ys gpu_behind_roof_ys masks_mine_ys masks_window_ys light_window_ys zoom_save_ys zoom_gameover_ys app_ring_list_ys
    equip_ys1 equip_ys2 battle_ys2 equip_blue_monster_ys equip_yellow_monster_ys equip_monster_back_ys equip_list_ys
    equip_fade_bios_ys equip_ice_ys
    app_menu_image_ys app_menu_chip_ys app_hiccup_ys app_stall_ys app_stall_device_ys scroll_ys scroll_back_ys
    app_prep_ys recomp_disc_ysjp recomp_lockstep_ysjp app_rhythm_ysjp app_crop_ysjp
    recomp_lockstep_fight_ysjp recomp_lockstep_menu_ysjp recomp_lockstep_equip_ysjp
    state_lockstep_ysjp state_lockstep_ys)
set(TESTS_HISTORY cd_pop_ys motion_save_ys crop_flash_ys item_window_ys motion_intro2_ys
    motion_cave_ys motion_light_ys motion_ys motion_temple_ys gpu_window_ys)
set(TESTS_PACKAGE app_package_ys app_launcher_ys app_package_ysjp app_launcher_ysjp)
# No test shows on screen or plays sound: the window opens hidden (PCE_HIDDEN_WINDOW, runtime/main.c: no
# fullscreen, no focus, no V-Sync) and the sound goes to SDL's dummy audio device (it consumes at the real pace:
# the sound queues of the real-time tests still count). Tests that measure real time or count what the window
# drew run alone (RUN_SERIAL): other heavy tests alongside would change the pacing.
set(TESTS_TEMPO_REAL app_stall_ys app_stall_device_ys app_hiccup_ys app_torn_window_ys app_load_no_border_ys app_rhythm_sewer_ys app_ring_list_ys
    app_menu_chip_ys app_mark_ys app_intro_ys app_menu_intro_ys app_crop_ys app_prep_ys app_rhythm_ysjp app_crop_ysjp)
foreach(group QUICK CONSOLE RECOMP HISTORY PACKAGE)
    string(TOLOWER ${group} label)
    foreach(t ${TESTS_${group}})
        if(TEST ${t})
            set_property(TEST ${t} APPEND PROPERTY LABELS ${label})  # next to the edition label (ys_edition)
        endif()
    endforeach()
endforeach()
get_property(ALL_TESTS DIRECTORY PROPERTY TESTS)
foreach(t ${ALL_TESTS})
    set_tests_properties(${t} PROPERTIES ENVIRONMENT "PCE_HIDDEN_WINDOW=1;SDL_AUDIO_DRIVER=dummy")
endforeach()
if(TEST battle_ys2)
    set_property(TEST battle_ys2 APPEND PROPERTY ENVIRONMENT "PCE_SMOOTH_STEPS=1")
endif()
foreach(t ${TESTS_TEMPO_REAL})
    if(TEST ${t})
        set_tests_properties(${t} PROPERTIES RUN_SERIAL TRUE)
    endif()
endforeach()
