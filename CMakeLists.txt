cmake_minimum_required(VERSION 3.15)
project(chess_engine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(chess
  src/main.cpp
  src/Position.cpp
  src/MoveGen.cpp
  src/Eval.cpp
  src/Search.cpp
)
