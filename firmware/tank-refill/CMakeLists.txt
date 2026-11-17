cmake_minimum_required(VERSION 3.22)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
project(mopbot_refill LANGUAGES C ASM)

set(MOPBOT_PUMP_DUTY_PERCENT 50 CACHE STRING "Pump PWM duty cycle (1 to 100)")
if(NOT MOPBOT_PUMP_DUTY_PERCENT MATCHES "^([1-9][0-9]?|100)$")
    message(FATAL_ERROR "MOPBOT_PUMP_DUTY_PERCENT must be an integer from 1 to 100")
endif()

set(STM32_SUPPORT "${CMAKE_CURRENT_SOURCE_DIR}/../mopbot")
set(LINKER_SCRIPT "${STM32_SUPPORT}/STM32G071xx_FLASH.ld")

add_executable(mopbot_refill
    main.c
    "${STM32_SUPPORT}/Core/Src/system_stm32g0xx.c"
    "${STM32_SUPPORT}/startup_stm32g071xx.s"
)
set_target_properties(mopbot_refill PROPERTIES SUFFIX ".elf" LINK_DEPENDS "${LINKER_SCRIPT}")
target_compile_features(mopbot_refill PRIVATE c_std_11)
target_compile_definitions(mopbot_refill PRIVATE STM32G071xx MOPBOT_PUMP_DUTY_PERCENT=${MOPBOT_PUMP_DUTY_PERCENT})
target_include_directories(mopbot_refill PRIVATE
    "${STM32_SUPPORT}/Drivers/CMSIS/Include"
    "${STM32_SUPPORT}/Drivers/CMSIS/Device/ST/STM32G0xx/Include"
    "${STM32_SUPPORT}/Drivers/STM32G0xx_HAL_Driver/Inc"
)
target_compile_options(mopbot_refill PRIVATE -mcpu=cortex-m0plus -mthumb -Os -Wall -Wextra -ffunction-sections -fdata-sections)
target_link_options(mopbot_refill PRIVATE -mcpu=cortex-m0plus -mthumb --specs=nano.specs --specs=nosys.specs
    "-T${LINKER_SCRIPT}" -Wl,--gc-sections -Wl,--print-memory-usage)
find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
add_custom_command(TARGET mopbot_refill POST_BUILD
    COMMAND "${ARM_OBJCOPY}" -O ihex "$<TARGET_FILE:mopbot_refill>" "${CMAKE_CURRENT_BINARY_DIR}/mopbot_refill.hex"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/mopbot_refill.hex"
    VERBATIM
)
