cmake_minimum_required(VERSION 3.21)
project(RichSong VERSION 1.1.0 LANGUAGES CXX)

# RichSong (C++17 + Qt 6) — Windows e Linux.
# Compilar: Qt 6.5+ com MSVC 2022 (o leitor do Spotify usa os controles de mídia do Windows via C++/WinRT).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network)
if(NOT WIN32)
    find_package(Qt6 REQUIRED COMPONENTS DBus) # Linux: Spotify pelo MPRIS
endif()

set(FONTES
    src/main.cpp
    src/App.cpp src/App.h
    src/Servidor.cpp src/Servidor.h
    src/Player.cpp src/Player.h
    src/Sistema.cpp src/Sistema.h
    src/Atualizador.cpp src/Atualizador.h
    recursos/recursos.qrc
)
if(WIN32)
    list(APPEND FONTES recursos/RichSong.rc)
endif()
qt_add_executable(RichSong WIN32 ${FONTES})
target_compile_definitions(RichSong PRIVATE RICHSONG_VERSION="${PROJECT_VERSION}")
target_link_libraries(RichSong PRIVATE Qt6::Widgets Qt6::Network)
if(WIN32)
    target_compile_definitions(RichSong PRIVATE UNICODE _UNICODE)
    target_link_libraries(RichSong PRIVATE user32 advapi32 crypt32)
else()
    target_link_libraries(RichSong PRIVATE Qt6::DBus)
endif()
if(MSVC)
    # Controles de mídia do sistema (SMTC): título, artista, play/pausa e posição exatos.
    target_compile_definitions(RichSong PRIVATE RICHSONG_SMTC=1)
    target_compile_options(RichSong PRIVATE /permissive- /EHsc /utf-8)
    target_link_libraries(RichSong PRIVATE windowsapp)
elseif(NOT MSVC)
    target_compile_options(RichSong PRIVATE -Wall -Wextra)
endif()

set_target_properties(RichSong PROPERTIES OUTPUT_NAME "RichSong")
