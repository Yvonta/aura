cmake_minimum_required(VERSION 3.22)
project(aura C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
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

# Raylib opties (gelden voor zowel Android als Desktop)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

if(ANDROID)

    list(APPEND CLIENT_SOURCES
        "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c"
    )

    set(PLATFORM "Android" CACHE STRING "" FORCE)
    add_subdirectory("${REPO_ROOT}/raylib" "${CMAKE_CURRENT_BINARY_DIR}/raylib")

    add_library(aura SHARED ${CLIENT_SOURCES})

    target_include_directories(aura PRIVATE
        "${REPO_ROOT}/include"
        "${REPO_ROOT}/src"
        "${REPO_ROOT}/raylib/src"
        "${REPO_ROOT}/raylib/src/external"
        "${ANDROID_PREFIX}/include"
        "${ANDROID_NDK}/sources/android/native_app_glue"
    )

    target_link_options(aura PRIVATE
        "-Wl,-u,ANativeActivity_onCreate"
    )

    target_link_libraries(aura PRIVATE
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
    
    target_compile_options(aura PRIVATE -g)

else()
    # Voeg raylib ook voor Linux/Desktop toe (of gebruik find_package als hij systeembreed staat)
    if(EXISTS "${REPO_ROOT}/raylib/CMakeLists.txt")
        add_subdirectory("${REPO_ROOT}/raylib" "${CMAKE_CURRENT_BINARY_DIR}/raylib")
    else()
        find_package(raylib REQUIRED)
    endif()

    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(LWS libwebsockets)
    endif()

    add_executable(aura ${CLIENT_SOURCES})

    target_include_directories(aura PRIVATE
        "${REPO_ROOT}/include"
        "${REPO_ROOT}/src"
        "${REPO_ROOT}/raylib/src"
        "${REPO_ROOT}/raylib/src/external"
    )

    if(LWS_FOUND)
        target_include_directories(aura PRIVATE ${LWS_INCLUDE_DIRS})
        target_link_libraries(aura PRIVATE ${LWS_LIBRARIES})
    else()
        target_link_libraries(aura PRIVATE websockets)
    endif()

    target_link_libraries(aura PRIVATE
        raylib
        X11
        pthread
        dl
        m
    )
endif()

if(NOT ANDROID)
    set_target_properties(aura PROPERTIES OUTPUT_NAME "aura-bin")

    # AppStream metainfo voor Ubuntu App Center (Publisher, License, Release datum)
    install(FILES "${REPO_ROOT}/packaging/com.yvonta.aura.metainfo.xml"
        DESTINATION "share/metainfo"
    )

    # Desktop launcher voor het startmenu en App Center koppeling
    install(FILES "${REPO_ROOT}/packaging/com.yvonta.aura.desktop"
        DESTINATION "share/applications"
    )

    # App-icoon installeren (zodat het grijze rondje verdwijnt)
    install(FILES "${REPO_ROOT}/assets/icon.png"
        DESTINATION "share/icons/hicolor/256x256/apps"
        RENAME "com.yvonta.aura.png"
    )

    # Installeer binary en wrapper-script in /usr/bin
    install(TARGETS aura RUNTIME DESTINATION bin)
    install(PROGRAMS "${REPO_ROOT}/scripts/aura.sh"
        DESTINATION bin
        RENAME aura
    )

    # Installeer config-bestand in /etc/yvonta/aura.conf
    install(FILES "${REPO_ROOT}/config/aura.conf"
        DESTINATION "/etc/yvonta"
    )

    # Installeer CC0-licentie volgens Debian-standaard
    install(FILES "${REPO_ROOT}/LICENSE"
        DESTINATION "share/doc/yvonta-aura"
        RENAME "copyright"
    )

    # Voorkom dat dpkg gebruikerswijzigingen overschrijft bij een update
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/conffiles" "/etc/yvonta/aura.conf\n")
    set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_CURRENT_BINARY_DIR}/conffiles")

    # CPack .deb configuratie
    set(CPACK_GENERATOR "DEB")
    set(CPACK_PACKAGE_NAME "yvonta-aura")
    set(CPACK_PACKAGE_VERSION "0.0.1")
    set(CPACK_PACKAGE_ARCHITECTURE "amd64")

    # Publisher & Contact informatie
    set(CPACK_PACKAGE_VENDOR "Yvonta")
    set(CPACK_PACKAGE_CONTACT "Dirk Jan Buter <hello@yvonta.com>")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Dirk Jan Buter <hello@yvonta.com>")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://yvonta.com")

    # Beschrijving & Categorie
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Yvonta Aura")
    set(CPACK_PACKAGE_DESCRIPTION "Yvonta Aura - AI persona cloning application.")
    set(CPACK_DEBIAN_PACKAGE_SECTION "sound")

    # Runtime dependencies voor het .deb pakket (aangezien SHLIBDEPS OFF staat)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libwebsockets19 | libwebsockets17 | libwebsockets16, libx11-6, libgl1, libasound2 | libasound2t64")

    # Licentiebestand & output-map
    set(CPACK_RESOURCE_FILE_LICENSE "${REPO_ROOT}/LICENSE")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
    set(CPACK_PACKAGE_DIRECTORY "${REPO_ROOT}/build-deb")

    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)

    include(CPack)
endif()

