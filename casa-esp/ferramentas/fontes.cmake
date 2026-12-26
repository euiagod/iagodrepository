# Listas de fontes comuns aos testes e ao simulador. Precisa de RAIZ e DEPS.
set(DIR_NUCLEO ${RAIZ}/firmware/components/nucleo)
set(DIR_UI ${RAIZ}/firmware/components/ui)
file(GLOB FONTES_NUCLEO CONFIGURE_DEPENDS ${DIR_NUCLEO}/*.cpp)
file(GLOB_RECURSE FONTES_UI CONFIGURE_DEPENDS ${DIR_UI}/*.cpp ${DIR_UI}/*.c)
file(GLOB FONTES_MBEDTLS ${DEPS}/mbedtls-3.6.5/library/*.c)
set(FONTES_MUNDO ${RAIZ}/simulador/src/nuvem_falsa.cpp ${RAIZ}/simulador/src/mundo_falso.cpp
    ${RAIZ}/simulador/src/foto_exemplo.cpp ${RAIZ}/simulador/src/jpeg_tjpgd.cpp ${DEPS}/lvgl/src/libs/tjpgd/tjpgd.c)
