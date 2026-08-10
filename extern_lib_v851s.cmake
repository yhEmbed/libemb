set(CMAKE_SYSTEM_NAME Linux)

set(TOOLCHAIN_PATH /home/jyh/works/linux/114_UTi120Splus/5.work/uti120splus/prebuilt/gcc/linux-x86/arm/toolchain-sunxi-glibc/toolchain//bin)
set(CMAKE_C_COMPILER ${TOOLCHAIN_PATH}/arm-openwrt-linux-gcc)
# set(CMAKE_C_FLAGS "-I${TOOL_PATH}/arm-rockchip830-linux-uclibcgnueabihf/include")
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PATH}/arm-openwrt-linux-g++)

set(CMAKE_PREFIX_PATH 
    ${CMAKE_PREFIX_PATH}
    /home/jyh/works/linux/114_UTi120Splus/5.work/uti120splus/out/v851s-uti120splus/compile_dir/target/rootfs/usr
)