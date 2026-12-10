cmake_minimum_required(VERSION 3.21)
project(Labs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- Библиотеки лежат В РЕПОЗИТОРИИ: third_party/x86-windows
# (это копия папки vcpkg_installed/x86-windows). vcpkg и интернет не нужны.
set(DEPS "${CMAKE_SOURCE_DIR}/third_party/x86-windows")
if(NOT EXISTS "${DEPS}/include")
  message(FATAL_ERROR "Libraries not found: ${DEPS}\nCopy vcpkg_installed/x86-windows to third_party/x86-windows (see README.txt).")
endif()
list(PREPEND CMAKE_PREFIX_PATH "${DEPS}")

find_package(SFML 2.6 COMPONENTS graphics window system CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(ImGui-SFML CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)
find_package(Eigen3 CONFIG REQUIRED)

# ---- add_lab(папка): собирает папку с main.cpp в отдельный exe
function(add_lab name)
  set(dir "${CMAKE_SOURCE_DIR}/${name}")
  file(GLOB srcs CONFIGURE_DEPENDS "${dir}/*.cpp" "${dir}/*.h")
  add_executable(${name} ${srcs} "lab0_smoke/optimisation.h" "lab0_smoke/test_functions.h" "lab3_integrals/runge_kutta.h" "lab3_integrals/test.h")

  target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/common")
  target_compile_definitions(${name} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN LAB_DIR="${dir}")
  target_compile_options(${name} PRIVATE /utf-8)
  target_link_libraries(${name} PRIVATE
    sfml-graphics sfml-window sfml-system
    imgui::imgui ImGui-SFML::ImGui-SFML implot::implot Eigen3::Eigen)

  # у каждой лабы своя папка вывода: out/build/win32/bin/<лаба>/<Debug|Release>
  set_target_properties(${name} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${name}")

  # DLL рядом с exe
  add_custom_command(TARGET ${name} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "$<IF:$<CONFIG:Debug>,${DEPS}/debug/bin,${DEPS}/bin>"
      "$<TARGET_FILE_DIR:${name}>")

  # конфиги лабы (папка data) рядом с exe
  if(EXISTS "${dir}/data")
    add_custom_command(TARGET ${name} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${dir}/data" "$<TARGET_FILE_DIR:${name}>")
  endif()
endfunction()

# ---- каждая папка lab*/ с main.cpp подхватывается автоматически
file(GLOB lab_dirs RELATIVE "${CMAKE_SOURCE_DIR}" CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/lab*")
foreach(d IN LISTS lab_dirs)
  if(IS_DIRECTORY "${CMAKE_SOURCE_DIR}/${d}" AND EXISTS "${CMAKE_SOURCE_DIR}/${d}/main.cpp")
    add_lab(${d})
  endif()
endforeach()
