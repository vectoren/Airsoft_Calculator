# CMakeList.txt: projekt CMake dla elementu Airsoft_Calculator, dołącz źródło i zdefiniuj
# tutaj logikę specyficzną dla projektu.
#

# Dodaj źródło do pliku wykonywalnego tego projektu.
add_executable (Airsoft_Calculator "Airsoft_Calculator.cpp" "Airsoft_Calculator.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET Airsoft_Calculator PROPERTY CXX_STANDARD 20)
endif()

# TODO: Dodaj testy i zainstaluj elementy docelowe w razie potrzeby.
