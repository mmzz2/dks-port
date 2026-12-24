cmake_minimum_required(VERSION 3.22)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
project(dks CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  add_compile_options(/utf-8 /W4 /wd4244 /wd4458 /D_CRT_SECURE_NO_WARNINGS /EHsc)
else()
  add_compile_options(-Wall -Wextra -fno-strict-aliasing)
endif()

include(cmake/deps.cmake)

file(GLOB GAME CONFIGURE_DEPENDS src/game/*.cpp)
list(FILTER GAME EXCLUDE REGEX "/hooks\\.cpp$")
file(GLOB COMPAT CONFIGURE_DEPENDS src/compat/*.cpp)
file(GLOB DEV CONFIGURE_DEPENDS src/dev/*.cpp)

# 게임과 호환 계층
add_library(dks_core STATIC ${GAME} ${COMPAT})
target_link_libraries(dks_core PUBLIC ymfm)

# 게임 실행 파일. 원본 코드 해석기는 들어가지 않는다
add_executable(dks src/app/main_sdl.cpp)
target_link_libraries(dks PRIVATE dks_core SDL3::SDL3)
if(WIN32)
  add_custom_command(TARGET dks POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:dks>)
endif()

# 창 없는 개발용 실행 파일: 원본과의 비교, 대본 실행
add_executable(dks_dev ${DEV} src/game/hooks.cpp)
target_link_libraries(dks_dev PRIVATE dks_core)
