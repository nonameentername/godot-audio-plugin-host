cmake_minimum_required(VERSION 3.15)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

project(godot-audio-plugin-host VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN TRUE)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(ENABLE_ASAN "Enable AddressSanitizer (address,undefined)" OFF)
option(AUDIO_PLUGIN_HOST_BUILD_CLI "Build standalone audio-plugin-host CLI" ON)
option(AUDIO_PLUGIN_HOST_BUILD_SHARED "Build libaudiopluginhost shared library" ON)
option(AUDIO_PLUGIN_HOST_BUILD_TESTS "Build dummy sine-wave test backend" ON)

set(CORE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/core/backend_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/audio_plugin_host_c_api.cpp
)

set(CORE_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/audio_plugin_host_backend.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/audio_plugin_host.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/backend_manager.h
)

# Static core library (also embeddable by Godot GDExtension / CLI)
add_library(audio_plugin_host_static STATIC ${CORE_SOURCES} ${CORE_HEADERS})
set_target_properties(audio_plugin_host_static PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    OUTPUT_NAME "audiopluginhost_static"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
target_compile_definitions(audio_plugin_host_static PUBLIC AUDIO_PLUGIN_HOST_STATIC)
target_include_directories(audio_plugin_host_static PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/core
)
if(UNIX AND NOT APPLE)
    target_link_libraries(audio_plugin_host_static PUBLIC ${CMAKE_DL_LIBS})
endif()

# Shared C-ABI library (for external integrations such as Unity / FFI / CLI)
if(AUDIO_PLUGIN_HOST_BUILD_SHARED)
    add_library(audiopluginhost SHARED ${CORE_SOURCES} ${CORE_HEADERS})
    set_target_properties(audiopluginhost PROPERTIES
        OUTPUT_NAME "audiopluginhost"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    )
    target_compile_definitions(audiopluginhost PRIVATE AUDIO_PLUGIN_HOST_EXPORTS)
    target_include_directories(audiopluginhost PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/core
    )
    if(UNIX AND NOT APPLE)
        target_link_libraries(audiopluginhost PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
        set_target_properties(audiopluginhost PROPERTIES PREFIX "")
        target_link_options(audiopluginhost PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Standalone CLI host
if(AUDIO_PLUGIN_HOST_BUILD_CLI)
    add_executable(audio-plugin-host
        ${CMAKE_CURRENT_SOURCE_DIR}/core/cli/main.cpp
    )
    set_target_properties(audio-plugin-host PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
    target_link_libraries(audio-plugin-host PRIVATE audio_plugin_host_static)
    if(MINGW)
        target_link_options(audio-plugin-host PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Built-in dummy sine-wave test backend for self-contained CLI and CI verification
if(AUDIO_PLUGIN_HOST_BUILD_TESTS)
    add_library(audio_plugin_host_dummy SHARED
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/dummy_backend/dummy_backend.cpp
    )
    target_include_directories(audio_plugin_host_dummy PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    set_target_properties(audio_plugin_host_dummy PROPERTIES
        OUTPUT_NAME "audio_plugin_host_dummy"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/backends"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/backends"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    )
    if(MINGW)
        set_target_properties(audio_plugin_host_dummy PROPERTIES PREFIX "")
        target_link_options(audio_plugin_host_dummy PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

if(ENABLE_ASAN AND UNIX)
    message(STATUS "Building with AddressSanitizer instrumentation")
    foreach(_tgt audio_plugin_host_static audiopluginhost audio-plugin-host audio_plugin_host_dummy)
        if(TARGET ${_tgt})
            target_compile_options(${_tgt} PRIVATE -fsanitize=address -fno-omit-frame-pointer -g)
            target_link_options(${_tgt} PRIVATE -fsanitize=address)
        endif()
    endforeach()
endif()
