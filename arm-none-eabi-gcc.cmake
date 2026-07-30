# ARM Cortex-M0+ cross-compiler toolchain for TI MSPM0G3507
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_VERSION 1)
set(CMAKE_SYSTEM_PROCESSOR cortex-m0plus)

# Specify the cross-compiler (MSYS2 ARM toolchain)
set(TOOLCHAIN_PREFIX "D:/Msys2/mingw64/bin")
set(CMAKE_C_COMPILER    ${TOOLCHAIN_PREFIX}/arm-none-eabi-gcc.exe)
set(CMAKE_CXX_COMPILER  ${TOOLCHAIN_PREFIX}/arm-none-eabi-g++.exe)
set(CMAKE_ASM_COMPILER  ${TOOLCHAIN_PREFIX}/arm-none-eabi-gcc.exe)
set(CMAKE_AR            ${TOOLCHAIN_PREFIX}/arm-none-eabi-ar.exe)
set(CMAKE_OBJCOPY       ${TOOLCHAIN_PREFIX}/arm-none-eabi-objcopy.exe)
set(CMAKE_OBJDUMP       ${TOOLCHAIN_PREFIX}/arm-none-eabi-objdump.exe)
set(SIZE                ${TOOLCHAIN_PREFIX}/arm-none-eabi-size.exe)

# Don't try to run compiled test programs on the host
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
