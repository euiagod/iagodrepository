file(GLOB FONTES ${CMAKE_CURRENT_LIST_DIR}/*.cpp)
idf_component_register(SRCS ${FONTES} INCLUDE_DIRS . REQUIRES mbedtls bblanchon__arduinojson)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
