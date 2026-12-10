cmake_minimum_required(VERSION 3.16)

project(DoomOpenGL VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilacion" FORCE)
endif()

file(GLOB FUENTES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.c")

add_executable(Doom ${FUENTES})
target_include_directories(Doom PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/bin")
set_target_properties(Doom PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(Doom PRIVATE -Wall)
endif()

find_package(OpenGL REQUIRED)

find_path(FREEGLUT_INCLUDE_DIR GL/freeglut.h)
find_library(FREEGLUT_LIBRARY NAMES freeglut_static freeglut glut)

if(NOT FREEGLUT_INCLUDE_DIR OR NOT FREEGLUT_LIBRARY)
    message(FATAL_ERROR "No se encontro freeglut. Windows: pacman -S mingw-w64-ucrt-x86_64-freeglut | Linux: sudo apt install freeglut3-dev | macOS: brew install freeglut")
endif()

target_include_directories(Doom PRIVATE "${FREEGLUT_INCLUDE_DIR}")

set(FREEGLUT_ESTATICO OFF)
if(FREEGLUT_LIBRARY MATCHES "\\.a$" AND NOT FREEGLUT_LIBRARY MATCHES "\\.dll\\.a$")
    set(FREEGLUT_ESTATICO ON)
endif()
message(STATUS "freeglut: ${FREEGLUT_LIBRARY} (estatico: ${FREEGLUT_ESTATICO})")

if(WIN32)
    target_link_libraries(Doom PRIVATE "${FREEGLUT_LIBRARY}" glu32 opengl32 gdi32 winmm)
    set_target_properties(Doom PROPERTIES WIN32_EXECUTABLE ON)
    if(FREEGLUT_ESTATICO)
        target_compile_definitions(Doom PRIVATE FREEGLUT_STATIC)
        target_link_options(Doom PRIVATE -static)
    else()
        target_link_options(Doom PRIVATE -static-libgcc)
    endif()
elseif(APPLE)
    target_compile_definitions(Doom PRIVATE GL_SILENCE_DEPRECATION)
    target_link_libraries(Doom PRIVATE "${FREEGLUT_LIBRARY}" OpenGL::GL OpenGL::GLU)
else()
    target_link_libraries(Doom PRIVATE "${FREEGLUT_LIBRARY}" OpenGL::GL OpenGL::GLU m)
    if(FREEGLUT_ESTATICO)
        find_package(X11 REQUIRED)
        target_link_libraries(Doom PRIVATE X11::X11)
        foreach(EXTRA Xi Xrandr Xxf86vm)
            if(TARGET X11::${EXTRA})
                target_link_libraries(Doom PRIVATE X11::${EXTRA})
            endif()
        endforeach()
    endif()
    set_target_properties(Doom PROPERTIES BUILD_RPATH "$ORIGIN" INSTALL_RPATH "$ORIGIN")
endif()

add_custom_target(jugar
    COMMAND $<TARGET_FILE:Doom>
    DEPENDS Doom
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL)

install(TARGETS Doom RUNTIME DESTINATION .)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/assets" DESTINATION .)

if(UNIX)
    if(APPLE)
        set(LANZADOR "${CMAKE_BINARY_DIR}/Jugar.command")
    else()
        set(LANZADOR "${CMAKE_BINARY_DIR}/Jugar.sh")
    endif()
    file(WRITE "${LANZADOR}" "#!/bin/sh\ncd \"$(dirname \"$0\")\"\n./Doom\n")
    install(PROGRAMS "${LANZADOR}" DESTINATION .)
endif()

if(WIN32 AND NOT FREEGLUT_ESTATICO)
    get_filename_component(CARPETA_LIB "${FREEGLUT_LIBRARY}" DIRECTORY)
    find_file(FREEGLUT_DLL NAMES libfreeglut.dll freeglut.dll HINTS "${CARPETA_LIB}/../bin" "${CARPETA_LIB}")
    if(FREEGLUT_DLL)
        install(FILES "${FREEGLUT_DLL}" DESTINATION .)
    endif()
endif()

set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_NAME "DOOM_OpenGL")
if(WIN32)
    set(CPACK_PACKAGE_FILE_NAME "DOOM_OpenGL_Windows")
elseif(APPLE)
    set(CPACK_PACKAGE_FILE_NAME "DOOM_OpenGL_macOS")
else()
    set(CPACK_PACKAGE_FILE_NAME "DOOM_OpenGL_Linux")
endif()
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_SOURCE_DIR}/dist")
include(CPack)
