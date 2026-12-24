# 외부 라이브러리. 버전과 해시를 고정한다. work/third_party/dl/에 같은 파일이 있으면 내려받지 않는다.
include(FetchContent)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

function(dks_fetch name file url hash)
  set(local ${CMAKE_SOURCE_DIR}/work/third_party/dl/${file})
  if(EXISTS ${local})
    set(url ${local})
  endif()
  FetchContent_Declare(${name} URL ${url} URL_HASH SHA256=${hash} SOURCE_SUBDIR unused)
  FetchContent_MakeAvailable(${name})
  set(${name}_SOURCE_DIR ${${name}_SOURCE_DIR} PARENT_SCOPE)
endfunction()

# OPL2 에뮬레이터 (BSD-3-Clause)
set(YMFM 7c14828549bcfc0fde5347aa32518eb25386d68b)
dks_fetch(ymfm ymfm-${YMFM}.zip https://github.com/aaronsgiles/ymfm/archive/${YMFM}.zip
  d042ca6cc9885f6f208379ab639d91346b228553ee8e8b2b7ef7d58995ac0c08)
add_library(ymfm STATIC ${ymfm_SOURCE_DIR}/src/ymfm_opl.cpp ${ymfm_SOURCE_DIR}/src/ymfm_adpcm.cpp ${ymfm_SOURCE_DIR}/src/ymfm_pcm.cpp)
target_include_directories(ymfm SYSTEM PUBLIC ${ymfm_SOURCE_DIR}/src)
if(MSVC)
  target_compile_options(ymfm PRIVATE /w)
else()
  target_compile_options(ymfm PRIVATE -w)
endif()

# SDL3 (zlib). Windows는 미리 빌드된 개발 묶음을, 안드로이드는 Gradle이 넘겨주는 AAR을 쓴다
if(MSVC)
  set(SDL 3.4.22)
  dks_fetch(sdl3 SDL3-devel-${SDL}-VC.zip https://github.com/libsdl-org/SDL/releases/download/release-${SDL}/SDL3-devel-${SDL}-VC.zip
    8e2abf2c6a0d91593b1cc9af6da5368f916da7fc8defae1bb1921247ba30954b)
  set(SDL3_DIR ${sdl3_SOURCE_DIR}/cmake)
endif()
if(ANDROID)
  find_package(SDL3 CONFIG)  # NDK만으로 dks_dev를 빌드할 때는 없다
else()
  find_package(SDL3 3.4 REQUIRED CONFIG)
endif()
