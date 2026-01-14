idf_component_register(
    SRCS "TempoTrackingMetronome.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_i2s
    PRIV_REQUIRES btt
)