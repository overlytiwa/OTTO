get_filename_component(OTTO_ROOT "../../.." ABSOLUTE BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")
idf_component_register(SRCS "main.cpp" "board.cpp"
    "${OTTO_ROOT}/src/core/animation.cpp"
    "${OTTO_ROOT}/src/core/activities.cpp"
    "${OTTO_ROOT}/src/core/behavior.cpp"
    "${OTTO_ROOT}/src/core/companion.cpp"
    "${OTTO_ROOT}/src/core/book_activities.cpp"
    "${OTTO_ROOT}/src/core/interaction.cpp"
    "${OTTO_ROOT}/src/graphics/face.cpp"
    "${OTTO_ROOT}/src/graphics/props.cpp"
    "${OTTO_ROOT}/src/graphics/information.cpp"
    "${OTTO_ROOT}/src/graphics/lvgl_view.cpp"
    INCLUDE_DIRS "." "${OTTO_ROOT}/include"
    PRIV_REQUIRES esp_timer)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
