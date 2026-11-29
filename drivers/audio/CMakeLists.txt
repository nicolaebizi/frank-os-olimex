pico_generate_pio_header(frankos
    ${CMAKE_CURRENT_LIST_DIR}/audio_i2s.pio
)

# ES8311 codec bring-up (I2C control side) — Olimex RP2350PC only
target_sources(frankos PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/es8311_init.c
)
target_include_directories(frankos PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)
target_link_libraries(frankos
    hardware_i2c
)
