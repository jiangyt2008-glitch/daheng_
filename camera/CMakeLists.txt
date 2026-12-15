cmake_minimum_required(VERSION 3.10)
project(daheng_camera C)

set(CMAKE_C_STANDARD 11)

# 大恒 Galaxy SDK 路径。
# Windows 上一般装在 C:/Program Files/Daheng Imaging/GalaxySDK
# 编的时候如果没自动找到，就手动传：
#   cmake -S . -B build -DGALAXY_INCLUDE_DIR="C:/.../GalaxySDK/Inc" -DGALAXY_LIB_DIR="C:/.../GalaxySDK/APIDll/Win64"
set(GALAXY_INCLUDE_DIR "" CACHE PATH "GxIAPI.h 所在目录")
set(GALAXY_LIB_DIR "" CACHE PATH "GxIAPI 库文件所在目录")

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
  target_link_libraries(daheng_camera PRIVATE GxIAPI)
  # 把 dll 拷到 exe 旁边，双击/直接跑都能找到
  if(EXISTS "${GALAXY_LIB_DIR}/GxIAPI.dll")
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
