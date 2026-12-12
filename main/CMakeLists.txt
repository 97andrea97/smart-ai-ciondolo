idf_component_register(
    SRCS "main.c" "tasto.c" "vibra.c" "microfono.c" "voce.c" "telefono.c" "ponte.c" "batteria.c" "memoria.c" "seriale.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES bt nvs_flash esp_driver_gpio driver esp_adc mbedtls json esp_app_format esp_timer
)
