cmake_minimum_required(VERSION 3.20)
project(DungeonGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(HM_TOUCH_PREVIEW "Show Android touch controls overlay on desktop for testing" OFF)

# Single-source build: same src/ and include/ power Linux desktop AND Android APK!
set(GAME_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
)

if(ANDROID)
    # Android NDK build (linked directly from android/app/build.gradle)
    find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio Network Main)
    add_library(dungeongame SHARED ${GAME_SOURCES})
    target_include_directories(dungeongame PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_options(dungeongame PRIVATE "-u" "ANativeActivity_onCreate")
    target_link_libraries(dungeongame PRIVATE
        SFML::Main
        SFML::Graphics
        SFML::Window
        SFML::System
        SFML::Audio
        SFML::Network
        android
        log
    )
else()
    # Linux desktop build
    find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio Network)
    add_executable(DungeonGame ${GAME_SOURCES})
    target_include_directories(DungeonGame PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(DungeonGame PRIVATE
        SFML::Graphics
        SFML::Window
        SFML::System
        SFML::Audio
        SFML::Network
    )
    target_compile_options(DungeonGame PRIVATE -Wall -Wextra -Wpedantic -O2)
    if(HM_TOUCH_PREVIEW)
        target_compile_definitions(DungeonGame PRIVATE HM_TOUCH_PREVIEW)
    endif()

    # Automated regression test suite (run via: ctest --output-on-failure)
    enable_testing()
    add_executable(hm_tests ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_hollow_manor.cpp)
    target_include_directories(hm_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hm_tests PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Network)
    target_compile_options(hm_tests PRIVATE -Wall -Wextra -Wpedantic -O2)
    add_test(NAME HollowManorRegressionTests COMMAND hm_tests)
endif()
