cmake_minimum_required(VERSION 3.25)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Oldest macOS it runs on")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Apple chips and Intel")
    project(AmpPlugin VERSION 0.3.0 LANGUAGES C CXX OBJC OBJCXX)
else()
    project(AmpPlugin VERSION 0.3.0 LANGUAGES C CXX)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")      # Windows: needs no extra Microsoft files
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# The plugin's window, name and codes come from this folder. The amp itself is in source/
set(EDITION skin CACHE STRING "Folder with the window and the name")
set(EDITION_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${EDITION}")

# JUCE: a copy in tools/ if there is one, otherwise the same version from GitHub
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/juce/JUCE-9.0.7")
    add_subdirectory(tools/juce/JUCE-9.0.7 juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
    FetchContent_MakeAvailable(juce)
endif()

include("${EDITION_DIR}/edition.cmake")
set(FORMATS VST3)
if(APPLE)
    list(APPEND FORMATS AU)
endif()
juce_add_plugin(AmpPlugin
    PRODUCT_NAME "${EDITION_NAME}" COMPANY_NAME "${EDITION_COMPANY}" BUNDLE_ID ${EDITION_BUNDLE}
    PLUGIN_MANUFACTURER_CODE ${EDITION_MAKER} PLUGIN_CODE ${EDITION_CODE} FORMATS ${FORMATS}
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE VST3_CATEGORIES Fx Distortion AU_MAIN_TYPE kAudioUnitType_Effect COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(PluginData HEADER_NAME "PluginData.h" NAMESPACE PluginData SOURCES resources/studio_room.wav fonts/Lato-Regular.ttf fonts/Lato-Bold.ttf)
target_sources(AmpPlugin PRIVATE source/Engine.cpp source/Processor.cpp "${EDITION_DIR}/Editor.cpp")
target_include_directories(AmpPlugin PUBLIC source "${EDITION_DIR}")

# The amp's maths gets its own fast settings
if(MSVC)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        set_source_files_properties(source/Engine.cpp PROPERTIES COMPILE_OPTIONS "/O2;/clang:-O3;/clang:-ffast-math;/clang:-fno-finite-math-only")
    else()
        set_source_files_properties(source/Engine.cpp PROPERTIES COMPILE_OPTIONS "/O2;/fp:fast")
    endif()
    add_compile_options(/utf-8)
    target_compile_options(AmpPlugin PRIVATE /utf-8)
elseif(APPLE)
    set_source_files_properties(source/Engine.cpp PROPERTIES COMPILE_OPTIONS "-O3;-Xarch_arm64;-mcpu=apple-m1;-ffast-math;-fno-finite-math-only")
else()
    set_source_files_properties(source/Engine.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-finite-math-only")
endif()
target_compile_definitions(AmpPlugin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 PLUGIN_VERSION="${PROJECT_VERSION}")
target_link_libraries(AmpPlugin PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC PluginData ${EDITION_LIBS} juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Tests: rigtest checks the sound, uitest presses the real buttons in a real window
foreach(T rigtest uitest)
    juce_add_console_app(${T} PRODUCT_NAME ${T})
    target_sources(${T} PRIVATE tests/${T}.cpp)
    target_include_directories(${T} PRIVATE source tests "${EDITION_DIR}")
    target_compile_definitions(${T} PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(${T} PRIVATE AmpPlugin juce::juce_audio_utils juce::juce_dsp)
    if(MSVC)
        target_compile_options(${T} PRIVATE /utf-8)
    endif()
    set_target_properties(${T} PROPERTIES EXCLUDE_FROM_ALL TRUE)
endforeach()
