cmake_minimum_required(VERSION 3.16)
project(Stereometria3D VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

find_package(OpenGL REQUIRED)

# Statyczne linkowanie
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# Wyłączenie nieużywanych modułów
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        2.6.2
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(SFML)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(glm)

add_subdirectory(external/glad)

# Główny plik wykonywalny aplikacji
add_executable(Stereometria3D
    src/main.cpp
    src/tasks/TaskValidator.cpp
    include/render/window.h
    include/solids/Solid3D.hpp
    include/tasks/Task.hpp
    include/tasks/TaskValidator.hpp
    include/utility/num.h
 "include/utility/vec.h" 
 "include/utility/globalSettings.h" 
 "include/solids/solid.h" 
 "include/utility/var3d.h" 
 "include/render/rendertask.h" 
 "include/render/renderqueue.h" "include/render/cam.h" "include/control/ClickManager.h" "include/utility/texLib.h" "include/render/mathText.h")

target_include_directories(Stereometria3D PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(Stereometria3D PRIVATE
    ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_link_libraries(Stereometria3D PRIVATE
    sfml-graphics
    sfml-window
    sfml-system
    OpenGL::GL
    glad
    glm::glm
)