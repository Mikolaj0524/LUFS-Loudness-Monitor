cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

project(${_name} VERSION ${_version} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" OFF)
option(ENABLE_QT "Use Qt functionality" OFF)

include(compilerconfig)
include(defaults)
include(helpers)

add_library(${CMAKE_PROJECT_NAME} MODULE)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE 
  src/plugin-main.cpp
  src/controller.cpp
  src/metric.cpp
  src/obs_utils.cpp
  src/qt_utils.cpp
)

find_package(libobs REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs)

if(ENABLE_FRONTEND_API)
  find_package(obs-frontend-api REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)
endif()

if(ENABLE_QT)
  find_package(Qt6 COMPONENTS Widgets Core REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets)
  target_compile_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header -Wno-comma>
  )
  set_target_properties(
    ${CMAKE_PROJECT_NAME}
    PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON
  )
endif()

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})

if(true)
    if(WIN32)
        file(TO_CMAKE_PATH "C:/ProgramData/obs-studio/plugins/${_name}" OBS_PLUGIN_BIN_DIR)

        add_custom_command(
          TARGET ${CMAKE_PROJECT_NAME}
          POST_BUILD
          COMMAND "${CMAKE_COMMAND}" -E make_directory "${OBS_PLUGIN_BIN_DIR}"
          COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                  "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>"
                  "${OBS_PLUGIN_BIN_DIR}/$<TARGET_FILE_NAME:${CMAKE_PROJECT_NAME}>"
          COMMENT "Copying $<TARGET_FILE_NAME:${CMAKE_PROJECT_NAME}> to ${OBS_PLUGIN_BIN_DIR}"
          VERBATIM
        )
    endif()

    if(UNIX AND NOT APPLE)
      set(OBS_PLUGIN_SLUG "lufs-loudness-monitor")
      set(OBS_PLUGIN_DIR "$ENV{HOME}/.config/obs-studio/plugins/${OBS_PLUGIN_SLUG}")
      set(OBS_PLUGIN_BIN_DIR "${OBS_PLUGIN_DIR}/bin/64bit")

      add_custom_command(
        TARGET ${CMAKE_PROJECT_NAME}
        POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${OBS_PLUGIN_BIN_DIR}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>"
                "${OBS_PLUGIN_BIN_DIR}/$<TARGET_FILE_NAME:${CMAKE_PROJECT_NAME}>"
        COMMENT "Copying $<TARGET_FILE_NAME:${CMAKE_PROJECT_NAME}> to ${OBS_PLUGIN_BIN_DIR}"
        VERBATIM
      )

      if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/data")
        add_custom_command(
          TARGET ${CMAKE_PROJECT_NAME}
          POST_BUILD
          COMMAND "${CMAKE_COMMAND}" -E copy_directory
                  "${CMAKE_CURRENT_SOURCE_DIR}/data"
                  "${OBS_PLUGIN_DIR}/data"
          VERBATIM
        )
      endif()
    endif()
endif()