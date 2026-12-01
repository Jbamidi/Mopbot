cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME mopbot)
set(MOPBOT_BOARD "CUSTOM_PCB" CACHE STRING "Firmware target board")
set_property(CACHE MOPBOT_BOARD PROPERTY STRINGS CUSTOM_PCB NUCLEO_G071RB NUCLEO_G071RB_HARDWARE)
if(NOT MOPBOT_BOARD STREQUAL "CUSTOM_PCB" AND NOT MOPBOT_BOARD STREQUAL "NUCLEO_G071RB" AND NOT MOPBOT_BOARD STREQUAL "NUCLEO_G071RB_HARDWARE")
    message(FATAL_ERROR "Unsupported MOPBOT_BOARD: ${MOPBOT_BOARD}")
endif()

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

if(MOPBOT_BOARD STREQUAL "NUCLEO_G071RB")
    set(MOPBOT_IMAGE_NAME mopbot_nucleo_g071rb)
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE MOPBOT_NUCLEO_G071RB)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE
        Core/Src/nucleo_app.c
        Core/Src/nucleo_motor_lock.c
        Core/Src/watchdog.c
        Core/Src/encoder.c
        Core/Src/speed_controller.c
        Core/Src/motor_command.c
    )
else()
    if(MOPBOT_BOARD STREQUAL "NUCLEO_G071RB_HARDWARE")
        set(MOPBOT_IMAGE_NAME mopbot_nucleo_hardware)
        target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE MOPBOT_NUCLEO_HARDWARE)
    else()
        set(MOPBOT_IMAGE_NAME mopbot)
    endif()
    # Add sources to executable
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE
        Core/Src/imu_i2c.c
        Core/Src/inertial_sensors.c
        Drivers/BMI270/bmi2.c
        Drivers/BMI270/bmi270_maximum_fifo.c
        Core/Src/operator_input.c
        Core/Src/power_monitor.c
        Core/Src/power_sensors.c
        Core/Src/bringup_command.c
        Core/Src/wheel_odometry.c
        Core/Src/board_config.c
        Core/Src/encoder.c
        Core/Src/wheel_encoders.c
        Core/Src/motor_output.c
        Core/Src/motor_test.c
        Core/Src/motor_command.c
        Core/Src/speed_controller.c
        Core/Src/robot_state.c
        Core/Src/robot_control.c
        Core/Src/differential_drive.c
        Core/Src/odometry.c
        Core/Src/navigation.c
        Core/Src/drive_controller.c
        Core/Src/drive_test.c
        Core/Src/pump_controller.c
        Core/Src/cliff.c
        Core/Src/cliff_sensors.c
        Core/Src/board_adc.c
        Core/Src/watchdog.c
        Core/Src/proximity.c
        Core/Src/proximity_sensors.c
        Core/Src/sensor_i2c.c
        Core/Src/vl53l0x_platform.c
        Drivers/VL53L0X/vl53l0x_api.c
        Drivers/VL53L0X/vl53l0x_api_core.c
        Drivers/VL53L0X/vl53l0x_api_calibration.c
        Drivers/VL53L0X/vl53l0x_api_ranging.c
        Drivers/VL53L0X/vl53l0x_api_strings.c
        # Add user sources here
    )
endif()
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${MOPBOT_IMAGE_NAME})

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Drivers/VL53L0X
    Drivers/BMI270
    # Add user defined include paths
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    USE_I2C_2V8
    STDINT_H
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_CURRENT_BINARY_DIR}/${MOPBOT_IMAGE_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_CURRENT_BINARY_DIR}/${MOPBOT_IMAGE_NAME}.bin
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/${MOPBOT_IMAGE_NAME}.hex ${CMAKE_CURRENT_BINARY_DIR}/${MOPBOT_IMAGE_NAME}.bin
)
