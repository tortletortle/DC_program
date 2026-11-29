cmake_minimum_required(VERSION 3.16 FATAL_ERROR)
project(supercap_ups C ASM)

set(WCH_SDK "${CMAKE_CURRENT_SOURCE_DIR}/sdk/ch32v20x/EVT/EXAM/SRC" CACHE PATH "WCH CH32V20x SDK root")
set(CH32_VARIANT "D6" CACHE STRING "CH32V20x variant D6/D8/D8W (selects startup + headers)")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_ASM_ATT_SYNTAX OFF)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND NOT DEFINED ENV{RISCV_GCC_PREFIX})
  message(WARNING "No RISC-V toolchain specified. Set -DCMAKE_TOOLCHAIN_FILE=cmake/riscv-none-elf-gcc.cmake "
                  "or put riscv-none-elf-gcc on PATH and set -DCMAKE_C_COMPILER=riscv-none-elf-gcc")
endif()

include_directories(
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${WCH_SDK}/Core
  ${WCH_SDK}/Peripheral/inc
  ${WCH_SDK}/Debug
)

set(APP_SRCS
  src/main.c
  src/app.c
  src/bsp.c
  src/system_ch32v20x.c
  src/ssd1306.c
)

set(SDK_SRCS
  ${WCH_SDK}/Startup/startup_ch32v20x_${CH32_VARIANT}.S
  ${WCH_SDK}/Core/core_riscv.c
  ${WCH_SDK}/Peripheral/src/ch32v20x_adc.c
  ${WCH_SDK}/Peripheral/src/ch32v20x_gpio.c
  ${WCH_SDK}/Peripheral/src/ch32v20x_rcc.c
  ${WCH_SDK}/Peripheral/src/ch32v20x_usart.c
  ${WCH_SDK}/Peripheral/src/ch32v20x_opa.c
  ${WCH_SDK}/Peripheral/src/ch32v20x_i2c.c
  ${WCH_SDK}/Peripheral/src/ch32v20x_misc.c
  ${WCH_SDK}/Debug/debug.c
)

set(LINKER_SCRIPT ${WCH_SDK}/Ld/Link.ld)

add_executable(supercap_ups ${APP_SRCS} ${SDK_SRCS})

target_compile_definitions(supercap_ups PRIVATE
  CH32V20x_${CH32_VARIANT}
  DEBUG
  USE_STDPERIPH_DRIVER
)

target_compile_options(supercap_ups PRIVATE
  -march=rv32imac_zicsr_zifencei -mabi=ilp32
  -Wall -Wextra -O2 -g -ffunction-sections -fdata-sections -fno-common
)

target_compile_options(supercap_ups PRIVATE
  $<$<COMPILE_LANGUAGE:ASM>:-march=rv32imac_zicsr_zifencei>
)

target_link_options(supercap_ups PRIVATE
  -mcpu=rv32imac -mabi=ilp32 -nostartfiles
  -T${LINKER_SCRIPT}
  -Wl,--gc-sections
  -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/supercap_ups.map
  -Wl,--cref
  -Wl,--defsym=__stack_size=2048
)

set_target_properties(supercap_ups PROPERTIES
  SUFFIX ".elf"
  LINKER_LANGUAGE C
)

add_custom_command(TARGET supercap_ups POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:supercap_ups>
          ${CMAKE_CURRENT_BINARY_DIR}/supercap_ups.hex
  COMMAND ${CMAKE_OBJCOPY} -O binary -S $<TARGET_FILE:supercap_ups>
          ${CMAKE_CURRENT_BINARY_DIR}/supercap_ups.bin
  COMMAND ${CMAKE_SIZE} $<TARGET_FILE:supercap_ups>
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMENT "Creating .hex / .bin"
  VERBATIM
)
