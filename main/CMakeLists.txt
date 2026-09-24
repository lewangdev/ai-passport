idf_component_register(
    SRCS "muse_main.c" "muse_model.c"
    INCLUDE_DIRS "."
    REQUIRES bsp esp_timer
)
target_add_binary_data(${COMPONENT_LIB}
    "${CMAKE_CURRENT_LIST_DIR}/../assets/images/muse/animation.muse" BINARY)
