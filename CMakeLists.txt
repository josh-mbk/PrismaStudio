cmake_minimum_required(VERSION 3.21)
project(PrismaStudio VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)   # prisma_core = DLL sur Windows
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)

option(PRISMA_BUILD_PLUGINS "Compiler les plugins d'exemple" ON)
option(PRISMA_BUILD_TESTS   "Compiler les tests unitaires"   ON)

# Qt 6.8 minimum : QAudioBufferOutput (audio des médias) + QScreenCapture / QWindowCapture
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Multimedia Network)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_subdirectory(src)
if(PRISMA_BUILD_PLUGINS)
  add_subdirectory(plugins)
endif()
if(PRISMA_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
