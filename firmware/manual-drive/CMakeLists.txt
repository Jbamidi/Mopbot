cmake_minimum_required(VERSION 3.22)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
project(mopbot_manual LANGUAGES C ASM)

set(MOPBOT_DRIVE_DUTY_PERCENT 15 CACHE STRING "Wheel PWM duty (1 to 30)")
set(MOPBOT_LEFT_FORWARD_SIGN -1 CACHE STRING "Left motor electrical forward sign (1 or -1)")
set(MOPBOT_RIGHT_FORWARD_SIGN 1 CACHE STRING "Right motor electrical forward sign (1 or -1)")
if(NOT MOPBOT_DRIVE_DUTY_PERCENT MATCHES "^([1-9]|[12][0-9]|30)$")
    message(FATAL_ERROR "MOPBOT_DRIVE_DUTY_PERCENT must be an integer from 1 to 30")
endif()
foreach(SIGN MOPBOT_LEFT_FORWARD_SIGN MOPBOT_RIGHT_FORWARD_SIGN)
    if(NOT "${${SIGN}}" MATCHES "^(-1|1)$")
        message(FATAL_ERROR "${SIGN} must be 1 or -1")
    endif()
endforeach()

set(STM32_SUPPORT "${CMAKE_CURRENT_SOURCE_DIR}/../mopbot")
set(LINKER_SCRIPT "${STM32_SUPPORT}/STM32G071xx_FLASH.ld")
add_executable(mopbot_manual
    main.c
    manual_control.c
    "${STM32_SUPPORT}/Core/Src/system_stm32g0xx.c"
    "${STM32_SUPPORT}/startup_stm32g071xx.s"
)
target_compile_features(mopbot_manual PRIVATE c_std_11)
target_compile_definitions(mopbot_manual PRIVATE
    STM32G071xx
    MOPBOT_DRIVE_DUTY_PERCENT=${MOPBOT_DRIVE_DUTY_PERCENT}
    MOPBOT_LEFT_FORWARD_SIGN=${MOPBOT_LEFT_FORWARD_SIGN}
    MOPBOT_RIGHT_FORWARD_SIGN=${MOPBOT_RIGHT_FORWARD_SIGN}
)
target_include_directories(mopbot_manual PRIVATE
    "${STM32_SUPPORT}/Drivers/CMSIS/Include"
    "${STM32_SUPPORT}/Drivers/CMSIS/Device/ST/STM32G0xx/Include"
    "${STM32_SUPPORT}/Drivers/STM32G0xx_HAL_Driver/Inc"
)
target_compile_options(mopbot_manual PRIVATE -mcpu=cortex-m0plus -mthumb -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections)
target_link_options(mopbot_manual PRIVATE
    -mcpu=cortex-m0plus -mthumb --specs=nano.specs --specs=nosys.specs
    "-T${LINKER_SCRIPT}" -Wl,--gc-sections -Wl,--print-memory-usage
)
set_target_properties(mopbot_manual PROPERTIES SUFFIX ".elf" LINK_DEPENDS "${LINKER_SCRIPT}")
find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
add_custom_command(TARGET mopbot_manual POST_BUILD
    COMMAND "${ARM_OBJCOPY}" -O ihex "$<TARGET_FILE:mopbot_manual>" "${CMAKE_CURRENT_BINARY_DIR}/mopbot_manual.hex"
    COMMAND "${ARM_OBJCOPY}" -O binary "$<TARGET_FILE:mopbot_manual>" "${CMAKE_CURRENT_BINARY_DIR}/mopbot_manual.bin"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/mopbot_manual.hex" "${CMAKE_CURRENT_BINARY_DIR}/mopbot_manual.bin"
    VERBATIM
)
