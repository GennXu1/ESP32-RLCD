# Main component CMakeLists.txt
idf_component_register(
    SRCS "main.c" "st7305_driver.c" "lcd_display.c" "test_patterns.c"
    INCLUDE_DIRS "."
)
