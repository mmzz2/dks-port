cmake_minimum_required(VERSION 3.22)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
# 정적 CRT: 배포본이 Visual C++ 재배포 패키지 없이 돈다
cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
project(dks VERSION 0.9.2 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  add_compile_options(/utf-8 /W4 /wd4244 /wd4458 /D_CRT_SECURE_NO_WARNINGS /EHsc)
else()
  # 원본과 같은 계산을 하도록 ARM에서 달라지는 것(char의 부호, 곱셈·덧셈 합치기)을 x86에 맞춘다
  add_compile_options(-Wall -Wextra -Wno-unused-parameter -fno-strict-aliasing -fsigned-char -ffp-contract=off)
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
if(ANDROID AND TARGET SDL3::SDL3)
  add_library(dks SHARED src/app/main_sdl.cpp)
  set_target_properties(dks PROPERTIES OUTPUT_NAME main)  # SDLActivity가 찾는 이름
elseif(TARGET SDL3::SDL3)
  add_executable(dks src/app/main_sdl.cpp)
endif()
if(TARGET dks)
  target_link_libraries(dks PRIVATE dks_core SDL3::SDL3)
  # 글자표를 문자열로 넣는다
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools/assets/glyphs.txt)
  file(READ tools/assets/glyphs.txt GLYPHS)
  string(REGEX REPLACE "[\r\n]" "" GLYPHS "${GLYPHS}")
  file(CONFIGURE OUTPUT generated/glyphs.inc CONTENT "R\"dks(@GLYPHS@)dks\"" @ONLY NEWLINE_STYLE UNIX)
  target_include_directories(dks PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
  target_include_directories(dks SYSTEM PRIVATE ${DKS_DL})
endif()
if(WIN32)
  add_custom_command(TARGET dks POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> ${DKS_DL}/NanumMyeongjo-ExtraBold.ttf ${DKS_DL}/neodgm.ttf ${CMAKE_SOURCE_DIR}/licenses/THIRD-PARTY.txt $<TARGET_FILE_DIR:dks>)
endif()

# 창 없는 개발용 실행 파일: 원본과의 비교, 대본 실행
add_executable(dks_dev ${DEV} src/game/hooks.cpp)
target_link_libraries(dks_dev PRIVATE dks_core)
