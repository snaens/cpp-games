cmake_minimum_required(VERSION 3.31)
project(games)

set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 23)

#add_executable(jazz "jazz.c")
#target_link_libraries(jazz m) #math.h lib
add_executable(tic-tac-toe "Tic-Tac-Toe.c")
add_executable(dice "Dice.c")
add_executable(azul "Azul.cpp")
target_link_libraries(azul ncursesw)
add_executable(input_demo "InputDemo.cpp")
target_link_libraries(input_demo ncursesw)
add_executable(test "testvec.cpp")
