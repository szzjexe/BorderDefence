cmake_minimum_required(VERSION 3.16)

project(untitled VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appuntitled
    main.cpp
    src/core/GameTypes.h
    src/core/BattlePath.h
    src/core/BattlePath.cpp
    src/core/BattleMap.h
    src/core/BattleMap.cpp
    src/core/Enemy.h
    src/core/Enemy.cpp
    src/core/Soldier.h
    src/core/Soldier.cpp
    src/core/Projectile.h
    src/core/Projectile.cpp
    src/core/Tower.h
    src/core/Tower.cpp
    src/core/WaveManager.h
    src/core/WaveManager.cpp
    src/core/GameWorld.h
    src/core/GameWorld.cpp
    src/ui/BestiaryDialog.h
    src/ui/BestiaryDialog.cpp
    src/ui/GameWidget.h
    src/ui/GameWidget.cpp
)

target_include_directories(appuntitled PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(appuntitled PRIVATE
    Qt6::Widgets
)

if(MSVC)
    target_compile_options(appuntitled PRIVATE /utf-8)
endif()

set_target_properties(appuntitled PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

install(TARGETS appuntitled
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
