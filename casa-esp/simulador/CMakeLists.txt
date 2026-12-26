# emcmake cmake -S simulador -B build/wasm -G Ninja && ninja -C build/wasm
# Resultado: simulador/publicado/index.html, um arquivo só, sem rede.
cmake_minimum_required(VERSION 3.16)
project(casa_simulador C CXX)
set(CMAKE_CXX_STANDARD 17)
set(RAIZ ${CMAKE_CURRENT_SOURCE_DIR}/..)
if(DEFINED ENV{CASA_DEPS})
  set(DEPS $ENV{CASA_DEPS})
else()
  set(DEPS ${RAIZ}/.deps)
endif()
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
include(${RAIZ}/ferramentas/fontes.cmake)
file(GLOB_RECURSE FONTES_LVGL ${DEPS}/lvgl/src/*.c)
add_library(terceiros STATIC ${FONTES_LVGL} ${FONTES_MBEDTLS})
target_include_directories(terceiros PUBLIC ${DEPS}/lvgl ${DEPS}/mbedtls-3.6.5/include ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(terceiros PUBLIC LV_CONF_INCLUDE_SIMPLE)
target_compile_options(terceiros PRIVATE -w -Os)
list(FILTER FONTES_MUNDO EXCLUDE REGEX "tjpgd\\.c$")  # já vem com a LVGL
add_executable(casa_motor src/ponte_wasm.cpp ${FONTES_NUCLEO} ${FONTES_UI} ${FONTES_MUNDO})
target_include_directories(casa_motor PRIVATE ${DIR_NUCLEO} ${DIR_UI} ${DEPS} ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(casa_motor PRIVATE terceiros)
target_compile_options(casa_motor PRIVATE -Os -Wall -Wno-missing-field-initializers)
set(EXPORTAR _malloc,_free)
target_link_options(casa_motor PRIVATE -Os -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=criarCasa -sENVIRONMENT=web,node
  -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=262144 -sEXPORTED_FUNCTIONS=${EXPORTAR} -sEXPORTED_RUNTIME_METHODS=ccall,HEAPU16)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(SAIDA ${CMAKE_CURRENT_SOURCE_DIR}/publicado/index.html)
add_custom_command(OUTPUT ${SAIDA}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/montar_pagina.py ${CMAKE_CURRENT_BINARY_DIR}/casa_motor.js ${SAIDA}
  DEPENDS casa_motor ${CMAKE_CURRENT_SOURCE_DIR}/montar_pagina.py ${CMAKE_CURRENT_SOURCE_DIR}/src/pagina.html ${CMAKE_CURRENT_SOURCE_DIR}/src/casa.js)
add_custom_target(pagina ALL DEPENDS ${SAIDA})
