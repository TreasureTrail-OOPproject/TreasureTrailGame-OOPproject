cmake_minimum_required(VERSION 3.16)

# Ensure compatibility with CMake 4.x (bundled in Visual Studio 2026 / 18)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

project(TreasureTrail LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Automatically discover bundled or local SFML installations first (instant offline builds)
set(LOCAL_SFML_DIR "")
foreach(CANDIDATE
    "${CMAKE_CURRENT_SOURCE_DIR}/external/SFML"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/SFML-2.6.2"
    "C:/SFML"
    "C:/SFML-2.6.2"
)
    if(EXISTS "${CANDIDATE}/include/SFML/Graphics.hpp")
        set(LOCAL_SFML_DIR "${CANDIDATE}")
        list(PREPEND CMAKE_PREFIX_PATH "${CANDIDATE}")
        break()
    endif()
endforeach()

# Try to find locally installed SFML (supports both SFML 3 and SFML 2.6)
find_package(SFML 3 COMPONENTS Graphics Window System Audio QUIET)
if(NOT SFML_FOUND)
    find_package(SFML 2.5 COMPONENTS graphics window system audio QUIET)
endif()

# Fallback: fetch SFML 2.6.2 automatically if not installed locally
if(NOT SFML_FOUND)
    include(FetchContent)
    message(STATUS "Local SFML not found. Fetching SFML 2.6.2 via FetchContent...")
    set(SFML_BUILD_AUDIO ON CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        SFML
        URL https://github.com/SFML/SFML/archive/refs/tags/2.6.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(SFML)
endif()

set(TREASURE_TRAIL_SOURCES
    src/main.cpp
    src/Inventory.cpp
    src/Dice.cpp
    src/Player.cpp
    src/TreasureChest.cpp
    src/Tile.cpp
    src/Board.cpp
    src/GameManager.cpp
    src/GameUI.cpp
)

add_executable(TreasureTrail ${TREASURE_TRAIL_SOURCES})

target_include_directories(TreasureTrail PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(TARGET SFML::Graphics)
    target_link_libraries(TreasureTrail PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Audio)
else()
    target_link_libraries(TreasureTrail PRIVATE sfml-graphics sfml-window sfml-system sfml-audio)
endif()

# Enable helpful warnings
if(MSVC)
    target_compile_options(TreasureTrail PRIVATE /W4 /permissive-)
else()
    target_compile_options(TreasureTrail PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Automatically copy SFML & OpenAL runtime DLLs next to TreasureTrail.exe on Windows
if(WIN32 AND NOT "${LOCAL_SFML_DIR}" STREQUAL "" AND EXISTS "${LOCAL_SFML_DIR}/bin")
    file(GLOB SFML_RUNTIME_DLLS "${LOCAL_SFML_DIR}/bin/*.dll")
    foreach(DLL_FILE ${SFML_RUNTIME_DLLS})
        add_custom_command(TARGET TreasureTrail POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${DLL_FILE}"
                "$<TARGET_FILE_DIR:TreasureTrail>"
        )
    endforeach()
endif()

# Automatically copy optional artwork/assets folder next to TreasureTrail.exe
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET TreasureTrail POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:TreasureTrail>/assets"
    )
endif()
