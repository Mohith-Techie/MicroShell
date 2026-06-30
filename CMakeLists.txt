cmake_minimum_required(VERSION 3.28.3)
project(MicroShell)

set(CMAKE_CXX_STANDARD 20)

add_executable(MicroShell
        main.cpp
        execute.cpp
        parse.cpp
        pipe.cpp
        redirect.cpp
        utility.cpp
        builtin.cpp
        signal.cpp
        job.cpp
        microshell.h
        job.h
)
target_link_libraries(MicroShell readline)