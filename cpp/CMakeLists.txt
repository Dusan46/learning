cmake_minimum_required(VERSION 3.20)
project(learning CXX)

# Use C++20, no compiler-specific extras
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build with debug information so the debugger works
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# Turn on warnings for every program
add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

##===========
# Programs
##===========
add_executable(ch0_hello ch0/hello.cpp)
add_executable(scratch scratch.cpp)
add_executable(ch01L5Q2 ch01/Lesson5_Quiz2.cpp)
add_executable(ch01LXQ3 ch01/LessonX_Quiz3.cpp)
add_executable(ch02L4Q5 ch02/Lesson4_Quiz5.cpp)
# Multiple files in one program
add_executable(ch02L8Q1 
ch02/L8Q1/main.cpp 
ch02/L8Q1/input.cpp
)
add_executable(ch02LxQ1_3
ch02/LxQ1_3/main.cpp
ch02/LxQ1_3/io.cpp
)
add_executable(ch03LxQ1
ch03/LxQ1.cpp
)
add_executable(ch03LxQ2
ch03/LxQ2.cpp
)
add_executable(ch03LxQ4
ch03/LxQ4.cpp
)
add_executable(ch04L10Q2
ch04/L10Q2.cpp
)
add_executable(ch04L12Q1n2
ch04/L12Q1n2.cpp
)
add_executable(ch04LxQ2
ch04/LxQ2.cpp
)
add_executable(ch04LxQ3
ch04/LxQ3.cpp
)
add_executable(ch05L7Q1
ch05/L7Q1.cpp
)
add_executable(ch05LxQ4
ch05/LxQ4.cpp
)
add_executable(ch06L3Q2
ch06/L3Q2.cpp
)
add_executable(ch06L8Q2
ch06/L8Q2.cpp
)
add_executable(ch06LxQ1
ch06/LxQ1.cpp
)
add_executable(ch07L3Q1
ch07/L3Q1.cpp
)
add_executable(ch07LxQ1
ch07/LxQ1.cpp
)
add_executable(ch07LxQ2
ch07/LxQ2.cpp
)
add_executable(ch07LxQ3
ch07/LxQ3.cpp
)
add_executable(ch08L6Q1
ch08/L6Q1.cpp
)
add_executable(ch08L8Q2
ch08/L8Q2.cpp
)
add_executable(ch08L8Q3
ch08/L8Q3.cpp
)
add_executable(ch08L8Q4
ch08/L8Q4.cpp
)
add_executable(ch08L10Q1
ch08/L10Q1.cpp
)
add_executable(ch08L10Q2
ch08/L10Q2.cpp
)
add_executable(ch08L10Q4
ch08/L10Q4.cpp
)
add_executable(ch08L10Q5
ch08/L10Q5.cpp
)
add_executable(ch08LxQ1
ch08/LxQ1.cpp
)
add_executable(ch08LxQ2
ch08/LxQ2.cpp
)
add_executable(ch08LxQ3
ch08/LxQ3.cpp
)
add_executable(ch10LxQ2
ch10/LxQ2.cpp
)
add_executable(ch11L9Q1
ch11/L9Q1.cpp
)
add_executable(ch11LxQ2
ch11/LxQ2.cpp
)
add_executable(chFLxQ1
chF/LxQ1.cpp
)
add_executable(ch12LxQ5
ch12/LxQ5.cpp
)
add_executable(ch13L6Q1
ch13/L6Q1.cpp
)
add_executable(ch13L10Q1
ch13/L10Q1.cpp
)
add_executable(ch13L10Q2
ch13/L10Q2.cpp
)
add_executable(ch13LxQ1
ch13/LxQ1.cpp
)
add_executable(ch13LxQ3
ch13/LxQ3.cpp
)