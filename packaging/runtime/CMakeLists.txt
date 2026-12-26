# SPDX-FileCopyrightText: 2026 Opus MC contributors
# SPDX-License-Identifier: BSD-3-Clause
cmake_minimum_required(VERSION 3.30)
project(OpusMCRuntime LANGUAGES CXX)

include(FetchContent)
find_program(PATCH_EXECUTABLE patch REQUIRED)
find_program(PKG_CONFIG_EXECUTABLE NAMES pkg-config HINTS /usr/bin)

set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(BUILD_TRANSLATIONS OFF CACHE BOOL "" FORCE)
set(BUILD_WITH_QT5 OFF CACHE BOOL "" FORCE)
set(BUILD_SASL_PLUGIN OFF CACHE BOOL "" FORCE)
set(KGAPI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_QCH OFF CACHE BOOL "" FORCE)
set(CMAKE_INSTALL_LIBDIR lib CACHE STRING "" FORCE)
set(KDE_INSTALL_LIBDIR lib CACHE STRING "" FORCE)
set(KDE_INSTALL_USE_QT_SYS_PATHS OFF CACHE BOOL "" FORCE)
set(CMAKE_INSTALL_RPATH "$ORIGIN")
set(CMAKE_PROJECT_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/inject.cmake")
include_directories("${CMAKE_CURRENT_SOURCE_DIR}")

function(opus_runtime_source name url hash)
    set(patch "${CMAKE_CURRENT_SOURCE_DIR}/patches/${name}.patch")
    set_property(
        DIRECTORY
        APPEND
        PROPERTY
            CMAKE_CONFIGURE_DEPENDS
                "${patch}"
    )
    file(SHA256 "${patch}" patch_hash)
    string(
        SUBSTRING "${patch_hash}"
        0
        16
        patch_id
    )
    set(content "${name}_${patch_id}")
    FetchContent_Declare(
        ${content}
        URL
            "${url}"
        URL_HASH "SHA256=${hash}"
        PATCH_COMMAND
            "${PATCH_EXECUTABLE}" --batch --forward -p1 -i "${patch}"
    )
    FetchContent_MakeAvailable(${content})
    FetchContent_GetProperties(${content} SOURCE_DIR source)
    set("${name}_SOURCE_DIR" "${source}" PARENT_SCOPE)
endfunction()

opus_runtime_source(
    qtkeychain
    https://codeload.github.com/frankosterfeld/qtkeychain/tar.gz/e86bc3cbb50b172be61ed857803a372412b6ad85
    a3364fe6b33b6272fc451788b44186e15b866d7afee42d67a5052df02de05ec2
)
opus_runtime_source(
    libkgapi
    https://codeload.github.com/KDE/libkgapi/tar.gz/b3843e858b892ba879fa614c9618ad001a9d8626
    933011f07361fa7cd21ff2a5013b4458ac50273ba1bd52d6ac2767e3fca94417
)
opus_runtime_source(
    kmailtransport
    https://codeload.github.com/KDE/kmailtransport/tar.gz/e3a73ac43ad9c5993f02741b52f2384196b3a16c
    1f810fe695c551a7c2703f3412b8f78f19878c24748da725d2f729ff3924e540
)
opus_runtime_source(
    accountwizard
    https://codeload.github.com/KDE/kmail-account-wizard/tar.gz/16d89580512c20484a4e5a8e8a3d613577a6987d
    517c1332a73fca21dc8403b27e662a0a5cb46a3e0cbdc0d64e602ccb3b57b85c
)
# Started from the payload's bin, with the private libraries beside it.
set_target_properties(
    accountwizard
    PROPERTIES
        INSTALL_RPATH
            "$ORIGIN/../lib"
)

install(
    TARGETS
        qt6keychain
        KPim6GAPICore
        KPim6MailTransport
    LIBRARY
        DESTINATION lib
        COMPONENT OpusRuntime
)
install(
    TARGETS
        accountwizard
    RUNTIME
        DESTINATION bin
        COMPONENT OpusRuntime
)
install(FILES "${qtkeychain_SOURCE_DIR}/COPYING" DESTINATION share/opus-mc/runtime/qtkeychain COMPONENT OpusRuntime)
install(
    DIRECTORY
        "${libkgapi_SOURCE_DIR}/LICENSES/"
    DESTINATION share/opus-mc/runtime/libkgapi/LICENSES
    COMPONENT OpusRuntime
)
install(
    DIRECTORY
        "${kmailtransport_SOURCE_DIR}/LICENSES/"
    DESTINATION share/opus-mc/runtime/kmailtransport/LICENSES
    COMPONENT OpusRuntime
)
install(
    DIRECTORY
        "${accountwizard_SOURCE_DIR}/LICENSES/"
    DESTINATION share/opus-mc/runtime/accountwizard/LICENSES
    COMPONENT OpusRuntime
)
install(
    FILES
        CMakeLists.txt
        profile_namespace.h
        inject.cmake
        agents.json
    DESTINATION share/opus-mc/runtime
    COMPONENT OpusRuntime
)
install(DIRECTORY patches DESTINATION share/opus-mc/runtime COMPONENT OpusRuntime)

option(OPUS_MC_RUNTIME_TESTING "Build isolated runtime contract tests" ON)
if(OPUS_MC_RUNTIME_TESTING)
    enable_testing()
    find_package(
        Qt6
        REQUIRED
        COMPONENTS
            Test
            Widgets
            DBus
    )
    add_executable(
        runtimeisolationtest
        tests/runtimeisolationtest.cpp
        "${CMAKE_CURRENT_SOURCE_DIR}/../../src/runtimeisolation.cpp"
    )
    set_target_properties(
        runtimeisolationtest
        PROPERTIES
            AUTOMOC
                ON
    )
    target_include_directories(runtimeisolationtest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../src")
    target_compile_definitions(
        runtimeisolationtest
        PRIVATE
            OPUS_MC_TEST_POLICY="${CMAKE_CURRENT_SOURCE_DIR}/agents.json"
    )
    target_link_libraries(
        runtimeisolationtest
        PRIVATE
            Qt6::Test
            Qt6::Widgets
            Qt6::DBus
            qt6keychain
            KPim6::GAPICore
            KPim6::MailTransport
            ${CMAKE_DL_LIBS}
    )
    add_test(
        NAME runtimeisolationtest
        COMMAND
            bash "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/runtime-isolation.sh" "$<TARGET_FILE:runtimeisolationtest>"
    )
    set_tests_properties(
        runtimeisolationtest
        PROPERTIES
            TIMEOUT
                90
    )
    add_executable(accountwizardtest tests/accountwizardtest.cpp)
    set_target_properties(
        accountwizardtest
        PROPERTIES
            AUTOMOC
                ON
    )
    target_include_directories(
        accountwizardtest
        PRIVATE
            "${accountwizard_SOURCE_DIR}/src"
            "${accountwizard_SOURCE_DIR}/src/ispdb"
    )
    target_link_libraries(
        accountwizardtest
        PRIVATE
            Qt6::Test
            Qt6::Widgets
            accountwizard_static
    )
    add_test(
        NAME accountwizardtest
        COMMAND
            bash "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/runtime-isolation.sh" "$<TARGET_FILE:accountwizardtest>"
    )
    set_tests_properties(
        accountwizardtest
        PROPERTIES
            TIMEOUT
                90
    )
    add_executable(globalmenutest tests/globalmenutest.cpp)
    set_target_properties(
        globalmenutest
        PROPERTIES
            AUTOMOC
                ON
    )
    target_link_libraries(
        globalmenutest
        PRIVATE
            Qt6::Test
            Qt6::Widgets
            Qt6::DBus
    )
    target_compile_definitions(
        globalmenutest
        PRIVATE
            OPUS_MC_TEST_POLICY="${CMAKE_CURRENT_SOURCE_DIR}/agents.json"
            OPUS_MC_TEST_LIBRARY_PATH="$<TARGET_FILE_DIR:qt6keychain>:$<TARGET_FILE_DIR:KPim6GAPICore>:$<TARGET_FILE_DIR:KPim6MailTransport>"
    )
endif()
