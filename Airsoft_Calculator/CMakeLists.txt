cmake_minimum_required(VERSION 3.20)
project(Airsoft_Calculator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

add_executable(Airsoft_Calculator "Airsoft_Calculator.cpp" "CONSTANTS.h" "CalculatorMethods.h" "Plotter.h")
target_link_libraries(Airsoft_Calculator PRIVATE ftxui::screen ftxui::dom ftxui::component)