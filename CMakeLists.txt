cmake_minimum_required(VERSION 3.19)
project(Zeeslag VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Network)

qt_add_executable(Zeeslag
    src/main.cpp
    header/app.h src/app.cpp
    # Spellogica
    header/coordinaat.h src/coordinaat.cpp
    header/raster.h
    header/fouten.h
    header/schip.h src/schip.cpp
    header/bord.h src/bord.cpp
    # Spelers
    header/speler.h src/speler.cpp
    header/mensspeler.h src/mensspeler.cpp
    header/computerspeler.h src/computerspeler.cpp
    header/slimmecomputer.h src/slimmecomputer.cpp
    # Spel en GUI
    header/spel.h src/spel.cpp
    header/bordwidget.h src/bordwidget.cpp
    header/hoofdvenster.h src/hoofdvenster.cpp
    # Website voor de tweede speler
    header/webserver.h src/webserver.cpp
)
qt_add_resources(Zeeslag "web" PREFIX "/" FILES web/index.html)
target_include_directories(Zeeslag PRIVATE header)
target_link_libraries(Zeeslag PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Network)
set_target_properties(Zeeslag PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)

if(MSVC)
    target_compile_options(Zeeslag PRIVATE /W4 /utf-8)
else()
    target_compile_options(Zeeslag PRIVATE -Wall -Wextra -Wpedantic)
endif()
