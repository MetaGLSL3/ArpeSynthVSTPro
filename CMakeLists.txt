cmake_minimum_required(VERSION 3.22)
project(ArpeSynthVSTPro VERSION 1.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(NOT WIN32)
    message(FATAL_ERROR "ArpeSynthVST Pro builds on Windows only")
endif()

add_compile_options(/utf-8)

option(ASM_SANITIZE_ADDRESS "Build with AddressSanitizer" OFF)
if(ASM_SANITIZE_ADDRESS)
    add_compile_options(/fsanitize=address /Zi)
    add_link_options(/INCREMENTAL:NO /DEBUG)
    foreach(flags CMAKE_C_FLAGS_DEBUG CMAKE_CXX_FLAGS_DEBUG)
        string(REPLACE "/RTC1" "" ${flags} "${${flags}}")
    endforeach()
endif()

include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS Source/Core/*.cpp)
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS Source/Plugin/*.cpp Source/Ui/*.cpp Source/Visual/*.cpp)

add_library(ASMCore STATIC ${CORE_SOURCES})
target_include_directories(ASMCore PUBLIC Source)

add_executable(PresetLab Tools/PresetLab/Main.cpp)
target_link_libraries(PresetLab PRIVATE ASMCore)

file(GLOB ART_SOURCES CONFIGURE_DEPENDS Assets/Png/*.png Assets/Svg/*.svg Assets/Shaders/*.vert Assets/Shaders/*.frag)
juce_add_binary_data(ASMAssets NAMESPACE ASMAssets SOURCES Presets/Factory/factory_bank.json.gz LICENSE NOTICE ${ART_SOURCES})

juce_add_plugin(ArpeSynthVSTPro
    PRODUCT_NAME "ArpeSynthVST Pro"
    COMPANY_NAME "MetaGLSL"
    COMPANY_COPYRIGHT "Copyright (c) 2026 Patrick JAILLET - MetaGLSL"
    BUNDLE_ID com.metaglsl.ASMvstpro
    PLUGIN_MANUFACTURER_CODE Mgls
    PLUGIN_CODE ASMP
    FORMATS VST3 Standalone
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Icon/app_icon.png"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Instrument Synth
    NEEDS_CURL FALSE
    NEEDS_WEB_BROWSER FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(ArpeSynthVSTPro PRIVATE ${APP_SOURCES})

target_compile_definitions(ArpeSynthVSTPro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_WASAPI=1
    JUCE_DIRECTSOUND=1
    JUCE_ASIO=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ArpeSynthVSTPro
    PRIVATE
        ASMCore
        ASMAssets
        juce::juce_audio_utils
        juce::juce_opengl
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

set(ASM_WARNINGS /W4 /WX)
target_compile_options(ASMCore PRIVATE ${ASM_WARNINGS})
target_compile_options(PresetLab PRIVATE ${ASM_WARNINGS})
set_source_files_properties(${APP_SOURCES} PROPERTIES COMPILE_OPTIONS "${ASM_WARNINGS}")

option(ASM_BUILD_TESTS "Build tests" ON)
if(ASM_BUILD_TESTS)
    FetchContent_Declare(Catch2 GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG v3.16.1 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(Catch2)
    enable_testing()
    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS Tests/*.cpp)
    add_executable(ASMTests ${TEST_SOURCES})
    set_source_files_properties(${TEST_SOURCES} PROPERTIES COMPILE_OPTIONS "${ASM_WARNINGS}")
    target_compile_definitions(ASMTests PRIVATE ASM_SNAPSHOT_DIR="${CMAKE_SOURCE_DIR}/build/snapshots")
    target_link_libraries(ASMTests PRIVATE ArpeSynthVSTPro ASMCore ASMAssets Catch2::Catch2WithMain)
    target_include_directories(ASMTests PRIVATE Source $<TARGET_PROPERTY:ArpeSynthVSTPro,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ASMTests PRIVATE $<TARGET_PROPERTY:ArpeSynthVSTPro,COMPILE_DEFINITIONS>)
    if(ASM_SANITIZE_ADDRESS)
        get_filename_component(ASM_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        set(ASM_ASAN_RUNTIME "${ASM_COMPILER_DIR}/clang_rt.asan_dynamic-x86_64.dll")
        if(NOT EXISTS "${ASM_ASAN_RUNTIME}")
            message(FATAL_ERROR "AddressSanitizer runtime not found: ${ASM_ASAN_RUNTIME}")
        endif()
        add_custom_command(TARGET ASMTests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ASM_ASAN_RUNTIME}" "$<TARGET_FILE_DIR:ASMTests>")
    endif()
    include(${catch2_SOURCE_DIR}/extras/Catch.cmake)
    catch_discover_tests(ASMTests ADD_TAGS_AS_LABELS)
endif()
