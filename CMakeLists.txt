cmake_minimum_required(VERSION 3.20)
project(RockYourBaby C)

set(CMAKE_C_STANDARD 99)

add_executable(RockYourBaby
        algorithm.c
        algorithm.h
        main.c
        fake_baby.c
        fake_baby.h
        board_main.c
)

target_compile_options(RockYourBaby PRIVATE -Wall -Wextra -Wshadow)