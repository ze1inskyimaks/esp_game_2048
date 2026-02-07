idf_component_register(
        SRCS "game_in_heap.c"
        SRCS "components/ssd1306_i2c.c"
        SRCS "controller_driver/controller-driver.c"
        SRCS "game_logic/game_logic.c"

        INCLUDE_DIRS "game_logic"
        INCLUDE_DIRS "controller_driver"
        INCLUDE_DIRS "components"
        INCLUDE_DIRS "."
)
