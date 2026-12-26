file(GLOB_RECURSE FONTES ${CMAKE_CURRENT_LIST_DIR}/*.cpp ${CMAKE_CURRENT_LIST_DIR}/*.c)
idf_component_register(SRCS ${FONTES} INCLUDE_DIRS . REQUIRES nucleo lvgl__lvgl)
