cmake_minimum_required(VERSION 3.10)
project(Lab11)

set(CMAKE_CXX_STANDARD 17)
add_definitions(-D_USE_MATH_DEFINES)

add_executable(Lab11 main.cpp)

# Пути vcpkg
set(VCPKG_ROOT "C:/vcpkg-master/vcpkg")
set(VCPKG_INSTALLED_DIR "${VCPKG_ROOT}/installed/x64-windows")

# Заголовки
target_include_directories(Lab11 PRIVATE
    "${VCPKG_INSTALLED_DIR}/include"
)

# Библиотеки
target_link_directories(Lab11 PRIVATE
    "${VCPKG_INSTALLED_DIR}/lib"
    "${VCPKG_INSTALLED_DIR}/debug/lib"
)

# Используем правильные имена библиотек из vcpkg
target_link_libraries(Lab11 PRIVATE
    glfw3dll.lib    # Динамическая версия GLFW
    glew32.lib      # GLEW
    opengl32.lib    # OpenGL
)