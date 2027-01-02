# Set the minimum required CMake version
cmake_minimum_required(VERSION 3.10)

# Set the project name and language
project(CppChessEngine CXX)

# Set the C++ standard (use 17 for better compatibility)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specify the include directory
include_directories(${PROJECT_SOURCE_DIR}/include)

# Specify the source directory
set(SOURCE_DIR src)

# Automatically collect all source files in the src directory
file(GLOB SOURCES
    ${SOURCE_DIR}/*.cpp
)

# Find all `.a` files in the lib folder dynamically
file(GLOB LIB_FILES
    ${PROJECT_SOURCE_DIR}/lib/*.a
)

# Add the executable target
add_executable(chess_engine ${SOURCES})

# Link libraries statically
set(CMAKE_EXE_LINKER_FLAGS "-static")
target_link_libraries(chess_engine ${LIB_FILES})

# Optionally, set the output directory for the executable
set_target_properties(chess_engine PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
