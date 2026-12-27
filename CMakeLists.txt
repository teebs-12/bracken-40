cmake_minimum_required(VERSION 3.25)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Oldest macOS it runs on")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Apple chips and Intel")
    project(AmpPlugin VERSION 0.4.1 LANGUAGES C CXX OBJC OBJCXX)
else()
    project(AmpPlugin VERSION 0.4.1 LANGUAGES C CXX)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")      # Windows: needs no extra Microsoft files
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)


# JUCE: a copy in tools/ if there is one, otherwise the same version from GitHub
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/juce/JUCE-9.0.7")
    add_subdirectory(tools/juce/JUCE-9.0.7 juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
    FetchContent_MakeAvailable(juce)
endif()

# One plugin, Bracken 40. Its looks are skins (skins/). The two codes are in every saved project, so never change them
set(EDITION_NAME "Bracken 40")
set(EDITION_COMPANY "teebs-12")
set(EDITION_BUNDLE com.teebs12.bracken40)
set(EDITION_MAKER Brkn)
set(EDITION_CODE Bk40)
set(FORMATS VST3)
if(APPLE)
    list(APPEND FORMATS AU)
endif()
juce_add_plugin(AmpPlugin
    PRODUCT_NAME "${EDITION_NAME}" COMPANY_NAME "${EDITION_COMPANY}" BUNDLE_ID ${EDITION_BUNDLE}
    PLUGIN_MANUFACTURER_CODE ${EDITION_MAKER} PLUGIN_CODE ${EDITION_CODE} FORMATS ${FORMATS}
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE VST3_CATEGORIES Fx Distortion AU_MAIN_TYPE kAudioUnitType_Effect COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(PluginData HEADER_NAME "PluginData.h" NAMESPACE PluginData SOURCES resources/studio_room.wav fonts/Lato-Regular.ttf fonts/Lato-Bold.ttf
    skins/built/FernGreen.brackenskin skins/built/PressedSpecimen.brackenskin skins/built/DarkCombo.brackenskin skins/built/Claudius.brackenskin)
target_sources(AmpPlugin PRIVATE source/Realtime.cpp source/Engine.cpp source/Processor.cpp source/Editor.cpp)
target_include_directories(AmpPlugin PUBLIC source)

# The amp's maths gets its own fast settings. The plugin plays the real-time engine (Realtime.cpp); the true circuit (Engine.cpp) teaches it, and plays while its lamp is lit
set(FAST_SOURCES source/Engine.cpp source/Realtime.cpp)
if(MSVC)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        set_source_files_properties(${FAST_SOURCES} PROPERTIES COMPILE_OPTIONS "/O2;/clang:-O3;/clang:-ffast-math;/clang:-fno-finite-math-only")
    else()
        set_source_files_properties(${FAST_SOURCES} PROPERTIES COMPILE_OPTIONS "/O2;/fp:fast")
    endif()
    add_compile_options(/utf-8)
    target_compile_options(AmpPlugin PRIVATE /utf-8)
elseif(APPLE)
    set_source_files_properties(${FAST_SOURCES} PROPERTIES COMPILE_OPTIONS "-O3;-Xarch_arm64;-mcpu=apple-m1;-ffast-math;-fno-finite-math-only")
else()
    set_source_files_properties(${FAST_SOURCES} PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
endif()
target_compile_definitions(AmpPlugin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 PLUGIN_VERSION="${PROJECT_VERSION}")
target_link_libraries(AmpPlugin PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC PluginData juce::juce_recommended_config_flags)
# Whole-plugin optimisation crashes GitHub's Linux compiler (GCC 11), so Linux goes without it
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(AmpPlugin PUBLIC juce::juce_recommended_lto_flags)
endif()

# The teacher: renders the true circuit for the real-time engine to learn from
juce_add_console_app(teacher PRODUCT_NAME teacher)
target_sources(teacher PRIVATE tests/teacher.cpp source/Engine.cpp)
target_include_directories(teacher PRIVATE source)
target_link_libraries(teacher PRIVATE juce::juce_audio_formats juce::juce_dsp juce::juce_recommended_config_flags)
set_target_properties(teacher PROPERTIES EXCLUDE_FROM_ALL TRUE)
if(APPLE)
    set_source_files_properties(source/Engine.cpp TARGET_DIRECTORY teacher PROPERTIES COMPILE_OPTIONS "-O3;-Xarch_arm64;-mcpu=apple-m1;-ffast-math;-fno-finite-math-only")
endif()

# Tests: rigtest checks the sound, uitest presses the real buttons in a real window
foreach(T rigtest uitest)
    juce_add_console_app(${T} PRODUCT_NAME ${T})
    target_sources(${T} PRIVATE tests/${T}.cpp)
    target_include_directories(${T} PRIVATE source tests)
    target_compile_definitions(${T} PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(${T} PRIVATE AmpPlugin juce::juce_audio_utils juce::juce_dsp)
    if(MSVC)
        target_compile_options(${T} PRIVATE /utf-8)
    endif()
    set_target_properties(${T} PROPERTIES EXCLUDE_FROM_ALL TRUE)
endforeach()

# Listening tests: the same plugin rendering a file, with the real-time engine (render) or the true circuit (render_true)
juce_add_console_app(render PRODUCT_NAME render)
target_sources(render PRIVATE tests/render.cpp)
target_link_libraries(render PRIVATE AmpPlugin juce::juce_audio_utils juce::juce_dsp)
juce_add_console_app(render_true PRODUCT_NAME render_true)
target_sources(render_true PRIVATE tests/render.cpp source/Processor.cpp source/Editor.cpp source/Engine.cpp)
target_include_directories(render_true PRIVATE source)
target_compile_definitions(render_true PRIVATE TRUE_CIRCUIT=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 PLUGIN_VERSION="${PROJECT_VERSION}")
target_link_libraries(render_true PRIVATE juce::juce_audio_utils juce::juce_dsp PluginData juce::juce_recommended_config_flags)
set_target_properties(render render_true PROPERTIES EXCLUDE_FROM_ALL TRUE)

# The Claudius skin's pictures, from v0.3.1's window: claudiusskin <out folder> fonts, then skins/pack.py
juce_add_console_app(claudiusskin PRODUCT_NAME claudiusskin)
target_sources(claudiusskin PRIVATE skins/src/claudius.cpp)
target_compile_definitions(claudiusskin PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(claudiusskin PRIVATE juce::juce_gui_basics juce::juce_recommended_config_flags)
set_target_properties(claudiusskin PROPERTIES EXCLUDE_FROM_ALL TRUE)

# Tools that aren't part of the public project, if this copy has them
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/private/CMakeLists.txt")
    add_subdirectory(private)
endif()
