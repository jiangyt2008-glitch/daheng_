cmake_minimum_required(VERSION 3.10)
project(daheng_camera C)

set(CMAKE_C_STANDARD 11)

# 大恒 Galaxy SDK 路径。
# Windows 上一般装在 C:/Program Files/Daheng Imaging/GalaxySDK
#   include: Development/VC SDK/inc
#   lib:     Development/VC SDK/lib/x64
#   dll:     APIDll/Win64/GxIAPI.dll
set(GALAXY_INCLUDE_DIR "" CACHE PATH "GxIAPI.h 所在目录")
set(GALAXY_LIB_DIR "" CACHE PATH "GxIAPI.lib 所在目录")
set(GALAXY_DLL "" CACHE FILEPATH "GxIAPI.dll 路径（可选，编译后拷到 exe 旁边）")

if(NOT GALAXY_INCLUDE_DIR OR NOT GALAXY_LIB_DIR)
  message(FATAL_ERROR
    "没有指定大恒 SDK 路径。请用 -DGALAXY_INCLUDE_DIR=... -DGALAXY_LIB_DIR=... 指定。")
endif()

add_executable(daheng_camera
  src/main.c
  src/camera.c
  src/simple_yaml.c
)

target_include_directories(daheng_camera PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${GALAXY_INCLUDE_DIR}
)

target_link_directories(daheng_camera PRIVATE ${GALAXY_LIB_DIR})

if(WIN32)
  # 直接链 .lib 的全路径，MinGW 和 MSVC 都能用
  if(EXISTS "${GALAXY_LIB_DIR}/GxIAPI.lib")
    target_link_libraries(daheng_camera PRIVATE "${GALAXY_LIB_DIR}/GxIAPI.lib")
  else()
    target_link_libraries(daheng_camera PRIVATE GxIAPI)
  endif()
  # 把 dll 拷到 exe 旁边，双击/直接跑都能找到
  if(GALAXY_DLL AND EXISTS "${GALAXY_DLL}")
    add_custom_command(TARGET daheng_camera POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${GALAXY_DLL}"
        "$<TARGET_FILE_DIR:daheng_camera>")
  elseif(EXISTS "${GALAXY_LIB_DIR}/GxIAPI.dll")
    add_custom_command(TARGET daheng_camera POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${GALAXY_LIB_DIR}/GxIAPI.dll"
        "$<TARGET_FILE_DIR:daheng_camera>")
  endif()
else()
  target_link_libraries(daheng_camera PRIVATE gxiapi)
endif()

# 编译后把配置文件拷过去，保证程序在 build 目录里也能找到
add_custom_command(TARGET daheng_camera POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/config"
    "$<TARGET_FILE_DIR:daheng_camera>/config")
