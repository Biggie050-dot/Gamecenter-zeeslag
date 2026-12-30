cmake_minimum_required(VERSION 3.19)
project(Zeeslag VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Network OpenGL)

qt_add_executable(Zeeslag
    src/main.cpp
    header/app.h src/app.cpp
    # Gamecenter: gedeeld door alle spellen
    header/startvenster.h src/startvenster.cpp
    header/beeld3d.h src/beeld3d.cpp
    header/gastserver.h src/gastserver.cpp
    header/linkvenster.h src/linkvenster.cpp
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
    header/zee3d.h src/zee3d.cpp
    header/hoofdvenster.h src/hoofdvenster.cpp
    # Opslaan en laden
    header/spelopslag.h src/spelopslag.cpp
    # Schaken
    header/stelling.h src/stelling.cpp
    header/schaakpartij.h src/schaakpartij.cpp
    header/schaakcomputer.h src/schaakcomputer.cpp
    header/schaakbord3d.h src/schaakbord3d.cpp
    header/schaakserver.h src/schaakserver.cpp
    header/schaakvenster.h src/schaakvenster.cpp
    # Website van Zeeslag voor de tweede speler
    header/webserver.h src/webserver.cpp
)
qt_add_resources(Zeeslag "web" PREFIX "/" FILES
    web/index.html web/schaken.html web/gast.js web/gast.css
)
target_include_directories(Zeeslag PRIVATE header)
target_include_directories(Zeeslag SYSTEM PRIVATE extern)  # nlohmann/json: één headerbestand, zit in dit project
target_link_libraries(Zeeslag PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Network Qt6::OpenGL)
set_target_properties(Zeeslag PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)

if(MSVC)
    target_compile_options(Zeeslag PRIVATE /W4 /utf-8)
else()
    target_compile_options(Zeeslag PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Unit tests: voer ze uit met "ctest" in de build-map of via Tools > Tests in Qt Creator.
find_package(Qt6 REQUIRED COMPONENTS Test)
enable_testing()

set(LOGICA
    src/coordinaat.cpp src/schip.cpp src/bord.cpp
    src/speler.cpp src/mensspeler.cpp src/computerspeler.cpp src/slimmecomputer.cpp
)
qt_add_executable(tst_logica tests/tst_logica.cpp ${LOGICA})
qt_add_executable(tst_spel tests/tst_spel.cpp ${LOGICA}
    header/spel.h src/spel.cpp
    header/gastserver.h src/gastserver.cpp
    header/webserver.h src/webserver.cpp
)
qt_add_executable(tst_opslag tests/tst_opslag.cpp ${LOGICA}
    header/spel.h src/spel.cpp
    header/spelopslag.h src/spelopslag.cpp
)
set(ZEESLAG_VENSTER ${LOGICA}
    header/spel.h src/spel.cpp
    header/spelopslag.h src/spelopslag.cpp
    header/gastserver.h src/gastserver.cpp
    header/linkvenster.h src/linkvenster.cpp
    header/webserver.h src/webserver.cpp
    header/beeld3d.h src/beeld3d.cpp
    header/bordwidget.h src/bordwidget.cpp
    header/zee3d.h src/zee3d.cpp
    header/hoofdvenster.h src/hoofdvenster.cpp
)
qt_add_executable(tst_venster tests/tst_venster.cpp ${ZEESLAG_VENSTER})
qt_add_executable(tst_schaakvenster tests/tst_schaakvenster.cpp ${ZEESLAG_VENSTER}
    src/stelling.cpp src/schaakpartij.cpp src/schaakcomputer.cpp
    header/schaakbord3d.h src/schaakbord3d.cpp
    header/schaakserver.h src/schaakserver.cpp
    header/schaakvenster.h src/schaakvenster.cpp
    header/startvenster.h src/startvenster.cpp
)
target_link_libraries(tst_venster PRIVATE Qt6::Widgets Qt6::OpenGL)
target_link_libraries(tst_schaakvenster PRIVATE Qt6::Widgets Qt6::OpenGL)
qt_add_executable(tst_schaak tests/tst_schaak.cpp
    src/stelling.cpp src/schaakpartij.cpp src/schaakcomputer.cpp
)
foreach(test tst_logica tst_spel tst_opslag tst_venster tst_schaak tst_schaakvenster)
    target_include_directories(${test} PRIVATE header)
    target_include_directories(${test} SYSTEM PRIVATE extern)
    target_link_libraries(${test} PRIVATE Qt6::Concurrent Qt6::Network Qt6::Test)
    if(MSVC)
        target_compile_options(${test} PRIVATE /utf-8)
    endif()
    add_test(NAME ${test} COMMAND ${test})
endforeach()
set_tests_properties(tst_venster tst_schaakvenster PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)  # test zonder scherm
