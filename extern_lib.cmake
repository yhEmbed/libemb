set(CMAKE_SYSTEM_NAME Linux)

set(TOOL_PATH  /home/jyh/works/linux/111_UTi260W/5.work/uti260w/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/)
set(TOOLCHAIN_PATH ${TOOL_PATH}/bin)
set(CMAKE_C_COMPILER ${TOOLCHAIN_PATH}/arm-rockchip830-linux-uclibcgnueabihf-gcc)
# set(CMAKE_C_FLAGS "-I${TOOL_PATH}/arm-rockchip830-linux-uclibcgnueabihf/include")
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PATH}/arm-rockchip830-linux-uclibcgnueabihf-g++)

set(CMAKE_PREFIX_PATH 
    ${CMAKE_PREFIX_PATH}
    /home/jyh/works/linux/301_luckfox_RV1103_1106/5.work/luckfox-pico-link/sysdrv/source/buildroot/buildroot-2023.02.6/output/target/usr
)

