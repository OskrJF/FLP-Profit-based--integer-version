cmake_minimum_required(VERSION 3.10)
project(FLP_Cost_Integer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3") 

# --- Gurobi Configuration (UPDATED FOR VERSION 12.0.3) ---
set(GUROBI_HOME "/Library/gurobi1203/macos_universal2")

include_directories(${GUROBI_HOME}/include)
link_directories(${GUROBI_HOME}/lib)

# --- Project Configuration ---
include_directories(include)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(flp_solver ${SOURCES})

# --- Link Gurobi Libraries ---
# Note: 'gurobi120' corresponds to the major.minor version of gurobi1203
target_link_libraries(flp_solver gurobi_c++ gurobi120)