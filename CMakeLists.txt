cmake_minimum_required(VERSION 3.16)
# La versione del programma la passa la compilazione su GitHub (VERSIONE_FIRMWARE = inizio del commit).
if(DEFINED ENV{VERSIONE_FIRMWARE})
    set(PROJECT_VER "$ENV{VERSIONE_FIRMWARE}")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(smart_ai_ciondolo)
