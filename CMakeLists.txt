cmake_minimum_required(VERSION 3.22)
project(personaclient C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(REPO_ROOT "/home/dirkjan/Documents/projects-macair/personaclient")
set(ANDROID_PREFIX "${REPO_ROOT}/third_party/android/arm64-v8a")

set(CLIENT_SOURCES
    "${REPO_ROOT}/src/main.c"
    "${REPO_ROOT}/src/commons.c"
    "${REPO_ROOT}/src/log.c"
    "${REPO_ROOT}/src/linkedlist.c"
    "${REPO_ROOT}/src/displaymanager.c"
    "${REPO_ROOT}/src/display3d.c"
    "${REPO_ROOT}/src/displaytext.c"
    "${REPO_ROOT}/src/buspackage.c"
    "${REPO_ROOT}/src/websocketclient.c"
    "${REPO_ROOT}/src/app.c"
    "${REPO_ROOT}/src/cubesplash.c"
    "${REPO_ROOT}/src/statelogo.c"
    "${REPO_ROOT}/src/statetycho.c"
    "${REPO_ROOT}/src/statemanager.c"
    "${REPO_ROOT}/src/ringbuffer.c"
    "${REPO_ROOT}/src/voweldetector.c"
    "${REPO_ROOT}/src/fftprocessor.c"
    "${REPO_ROOT}/src/audiogain.c"
    "${REPO_ROOT}/src/packagering.c"
    "${REPO_ROOT}/src/subtitles.c"
    "${REPO_ROOT}/src/deviceandroid.c"
    "${REPO_ROOT}/src/spectrum.c"
    "${REPO_ROOT}/src/lcusrelay.c"
    "${REPO_ROOT}/src/voiceprofile.c"
    "${REPO_ROOT}/src/clonemanager.c"
    "${REPO_ROOT}/src/deuscloud.c"
    "${REPO_ROOT}/src/clonedeus.c"
    "${REPO_ROOT}/src/clonesanta.c"
    "${REPO_ROOT}/src/falingblocks.c"
    "${REPO_ROOT}/src/inputtouch.c"
)

if(ANDROID)

    list(APPEND CLIENT_SOURCES
        "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c"
    )

    set(PLATFORM "Android" CACHE STRING "" FORCE)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    add_subdirectory("${REPO_ROOT}/raylib" "${CMAKE_CURRENT_BINARY_DIR}/raylib")

    add_library(personaclient SHARED ${CLIENT_SOURCES})

    target_include_directories(personaclient PRIVATE
        "${REPO_ROOT}/include"
        "${REPO_ROOT}/src"
        "${REPO_ROOT}/raylib/src"
        "${REPO_ROOT}/raylib/src/external"
        "${ANDROID_PREFIX}/include"
        "${ANDROID_NDK}/sources/android/native_app_glue"
    )

    target_link_options(personaclient PRIVATE
        "-Wl,-u,ANativeActivity_onCreate"
    )

    target_link_libraries(personaclient PRIVATE
        raylib
        "${ANDROID_PREFIX}/lib/libcurl.a"
        "${ANDROID_PREFIX}/lib/libwebsockets.a"
        "${ANDROID_PREFIX}/lib/libmbedtls.a"
        "${ANDROID_PREFIX}/lib/libmbedx509.a"
        "${ANDROID_PREFIX}/lib/libmbedcrypto.a"
        android
        log
        GLESv2
        EGL
        m
    )
    
    target_compile_options(personaclient PRIVATE -g)

else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(LWS libwebsockets)
    endif()

    add_executable(personaclient ${CLIENT_SOURCES})

    target_include_directories(personaclient PRIVATE
        "${REPO_ROOT}/include"
        "${REPO_ROOT}/src"
        "${REPO_ROOT}/raylib/src"
        "${REPO_ROOT}/raylib/src/external"
    )

    if(LWS_FOUND)
        target_include_directories(personaclient PRIVATE ${LWS_INCLUDE_DIRS})
        target_link_libraries(personaclient PRIVATE ${LWS_LIBRARIES})
    else()
        target_link_libraries(personaclient PRIVATE websockets)
    endif()

    target_link_libraries(personaclient PRIVATE
        raylib
        X11
        pthread
        dl
        m
    )
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT ANDROID)
    target_compile_options(personaclient PRIVATE -g -fsanitize=address)
    target_link_options(personaclient PRIVATE -fsanitize=address)
endif()

# Waar de binary terechtkomt bij installatie / in het .deb-pakket
install(TARGETS personaclient
    RUNTIME DESTINATION bin
)

# CPack .deb configuratie
install(TARGETS personaclient
    RUNTIME DESTINATION bin
)

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "personaclient")
set(CPACK_PACKAGE_VERSION "0.1.0")
set(CPACK_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_PACKAGE_CONTACT "Dirk Jan Buter <djbuter@gmail.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Yvonta Persona Client")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)

include(CPack)
