cmake_minimum_required(VERSION 3.24)
project(Hearthlord VERSION 0.4.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- CommonLibSSE-NG (git submodule, the same commit as Thane Stipend and Hearthshop): one DLL for SE 1.5.97, AE 1.6.x and 1.7.x
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(extern/CommonLibSSE-NG EXCLUDE_FROM_ALL)
include(extern/CommonLibSSE-NG/cmake/CommonLibSSE.cmake)

find_package(nlohmann_json CONFIG REQUIRED)

add_commonlibsse_plugin(${PROJECT_NAME}
    AUTHOR "evodube"
    USE_ADDRESS_LIBRARY
    SOURCES src/main.cpp src/Config.cpp src/Lang.cpp src/Holds.cpp src/Houses.cpp src/WebUi.cpp src/InKind.cpp src/Menu.cpp src/Hub.cpp src/Portraits.cpp src/GameCursor.cpp)

# (after add_commonlibsse_plugin: FindZLIB's regexes leave CMAKE_MATCH_* behind, which CommonLib's version parsing
# would read as the plugin version's fourth number)
find_package(ZLIB REQUIRED)

# the DLL's version details (Properties > Details: name, author, version): an unsigned DLL without them looks
# suspicious to antivirus heuristics
enable_language(RC)
configure_file(src/version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/version.rc @ONLY)
target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/version.rc)

target_include_directories(${PROJECT_NAME} PRIVATE src extern/SKSEMenuFramework)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
target_compile_definitions(${PROJECT_NAME} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json::nlohmann_json ZLIB::ZLIB ole32 windowscodecs)

if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /permissive- /Zc:preprocessor)
    target_link_options(${PROJECT_NAME} PRIVATE "$<$<CONFIG:Release>:/DEBUG:FULL;/OPT:REF;/OPT:ICF>")
endif()
