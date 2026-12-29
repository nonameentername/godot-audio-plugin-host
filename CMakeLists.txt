cmake_minimum_required(VERSION 3.15)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

project(godot-audio-plugin-host VERSION 0.1.0 LANGUAGES C CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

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
option(AUDIO_PLUGIN_HOST_BUILD_STATIC "Build libaudiopluginhost static library" ON)
option(AUDIO_PLUGIN_HOST_BUILD_SHARED "Build libaudiopluginhost shared library" ON)
option(AUDIO_PLUGIN_HOST_BUILD_TESTS "Build dummy sine-wave test backend" ON)
option(AUDIO_PLUGIN_HOST_INSTALL "Generate CMake install targets" ON)

set(CORE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/core/backend_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/audio_plugin_host_c_api.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/core/native_window.cpp
)

set(CORE_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/audio_plugin_host_backend.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/audio_plugin_host.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/backend_manager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/core/native_window.h
)

# Header-only target for format backend implementations (CLAP, LV2, VST3, AU)
add_library(audio_plugin_host_backend_headers INTERFACE)
add_library(audio-plugin-host::backend-headers ALIAS audio_plugin_host_backend_headers)
set_target_properties(audio_plugin_host_backend_headers PROPERTIES
    EXPORT_NAME "backend-headers"
)
target_include_directories(audio_plugin_host_backend_headers INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# Static core library (also embeddable by Godot GDExtension / CLI)
if(AUDIO_PLUGIN_HOST_BUILD_STATIC)
    add_library(audio_plugin_host_static STATIC ${CORE_SOURCES} ${CORE_HEADERS})
    add_library(audio-plugin-host::static ALIAS audio_plugin_host_static)
    set_target_properties(audio_plugin_host_static PROPERTIES
        EXPORT_NAME "static"
        POSITION_INDEPENDENT_CODE ON
        OUTPUT_NAME "audiopluginhost_static"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    )
    target_compile_definitions(audio_plugin_host_static PUBLIC AUDIO_PLUGIN_HOST_STATIC)
    target_include_directories(audio_plugin_host_static
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/core
    )
    if(UNIX AND NOT APPLE)
        target_link_libraries(audio_plugin_host_static PUBLIC ${CMAKE_DL_LIBS})
    elseif(APPLE)
        target_link_libraries(audio_plugin_host_static PUBLIC "-framework AppKit" "-framework CoreGraphics" objc)
    elseif(WIN32)
        target_link_libraries(audio_plugin_host_static PUBLIC user32 gdi32)
    endif()
endif()

# Shared C-ABI library (for external integrations such as Unity / FFI / CLI)
if(AUDIO_PLUGIN_HOST_BUILD_SHARED)
    add_library(audiopluginhost SHARED ${CORE_SOURCES} ${CORE_HEADERS})
    add_library(audio-plugin-host::shared ALIAS audiopluginhost)
    set_target_properties(audiopluginhost PROPERTIES
        EXPORT_NAME "shared"
        OUTPUT_NAME "audiopluginhost"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    )
    target_compile_definitions(audiopluginhost PRIVATE AUDIO_PLUGIN_HOST_EXPORTS)
    target_include_directories(audiopluginhost
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/core
    )
    if(UNIX AND NOT APPLE)
        target_link_libraries(audiopluginhost PRIVATE ${CMAKE_DL_LIBS})
    elseif(APPLE)
        target_link_libraries(audiopluginhost PRIVATE "-framework AppKit" "-framework CoreGraphics" objc)
    elseif(WIN32)
        target_link_libraries(audiopluginhost PRIVATE user32 gdi32)
    endif()
    if(MINGW)
        set_target_properties(audiopluginhost PROPERTIES PREFIX "")
        target_link_options(audiopluginhost PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Standalone CLI host
if(AUDIO_PLUGIN_HOST_BUILD_CLI)
    if(TARGET audio_plugin_host_static)
        add_executable(audio-plugin-host
            ${CMAKE_CURRENT_SOURCE_DIR}/core/cli/main.cpp
        )
        target_link_libraries(audio-plugin-host PRIVATE audio_plugin_host_static)
        target_include_directories(audio-plugin-host PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/core)
    else()
        add_executable(audio-plugin-host
            ${CMAKE_CURRENT_SOURCE_DIR}/core/cli/main.cpp
            ${CORE_SOURCES}
        )
        target_compile_definitions(audio-plugin-host PRIVATE AUDIO_PLUGIN_HOST_STATIC)
        target_include_directories(audio-plugin-host PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/core
        )
        if(UNIX AND NOT APPLE)
            target_link_libraries(audio-plugin-host PRIVATE ${CMAKE_DL_LIBS})
        elseif(APPLE)
            target_link_libraries(audio-plugin-host PRIVATE "-framework AppKit" "-framework CoreGraphics" objc)
        elseif(WIN32)
            target_link_libraries(audio-plugin-host PRIVATE user32 gdi32)
        endif()
    endif()
    set_target_properties(audio-plugin-host PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
    if(MINGW)
        target_link_options(audio-plugin-host PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Built-in dummy sine-wave test backend for self-contained CLI and CI verification
if(AUDIO_PLUGIN_HOST_BUILD_TESTS)
    add_library(audio_plugin_host_dummy SHARED
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/dummy_backend/dummy_backend.cpp
    )
    target_link_libraries(audio_plugin_host_dummy PRIVATE audio_plugin_host_backend_headers)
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

if(AUDIO_PLUGIN_HOST_INSTALL)
    set(_install_targets audio_plugin_host_backend_headers)
    if(TARGET audio_plugin_host_static)
        list(APPEND _install_targets audio_plugin_host_static)
    endif()
    if(TARGET audiopluginhost)
        list(APPEND _install_targets audiopluginhost)
    endif()

    install(TARGETS ${_install_targets}
        EXPORT audio-plugin-host-targets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    if(TARGET audio-plugin-host)
        install(TARGETS audio-plugin-host
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        )
    endif()

    install(FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/include/audio_plugin_host_backend.h
        ${CMAKE_CURRENT_SOURCE_DIR}/include/audio_plugin_host.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    set(AUDIO_PLUGIN_HOST_INSTALL_CMAKEDIR "${CMAKE_INSTALL_DATADIR}/audio-plugin-host")

    install(EXPORT audio-plugin-host-targets
        FILE audio-plugin-host-targets.cmake
        NAMESPACE audio-plugin-host::
        DESTINATION ${AUDIO_PLUGIN_HOST_INSTALL_CMAKEDIR}
    )

    configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/templates/audio-plugin-host-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/audio-plugin-host-config.cmake
        INSTALL_DESTINATION ${AUDIO_PLUGIN_HOST_INSTALL_CMAKEDIR}
    )

    if(NOT AUDIO_PLUGIN_HOST_BUILD_STATIC AND NOT AUDIO_PLUGIN_HOST_BUILD_SHARED)
        write_basic_package_version_file(
            ${CMAKE_CURRENT_BINARY_DIR}/audio-plugin-host-config-version.cmake
            VERSION ${PROJECT_VERSION}
            COMPATIBILITY SameMajorVersion
            ARCH_INDEPENDENT
        )
    else()
        write_basic_package_version_file(
            ${CMAKE_CURRENT_BINARY_DIR}/audio-plugin-host-config-version.cmake
            VERSION ${PROJECT_VERSION}
            COMPATIBILITY SameMajorVersion
        )
    endif()

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/audio-plugin-host-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/audio-plugin-host-config-version.cmake
        DESTINATION ${AUDIO_PLUGIN_HOST_INSTALL_CMAKEDIR}
    )
endif()
