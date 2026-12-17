cmake_minimum_required(VERSION 3.16)
project(alttpr_portable LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)

add_library(alttpr_core STATIC
    ui/src/storage/StorageManager.cpp
    ui/src/app/AppConfig.cpp
    ui/src/backend/GeneratorRunner.cpp
)
target_include_directories(alttpr_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/src
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/third_party
)

add_executable(alttpr-portable
    ui/src/main.cpp
    ui/src/app/Application.cpp
    ui/src/render/AlttpTheme.cpp
)
target_link_libraries(alttpr-portable PRIVATE alttpr_core ${SDL2_LIBRARIES} ${SDL2_TTF_LIBRARIES})
target_include_directories(alttpr-portable PRIVATE ${SDL2_INCLUDE_DIRS} ${SDL2_TTF_INCLUDE_DIRS})

enable_testing()
add_executable(alttpr_ui_tests ui/tests/UnitTests.cpp)
target_link_libraries(alttpr_ui_tests PRIVATE alttpr_core)
add_test(NAME alttpr_ui_tests COMMAND alttpr_ui_tests)
