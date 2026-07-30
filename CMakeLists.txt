# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.13)

option(ADD_HPGL "Add HPGL plugin" OFF)
 # Note: WiFi and Ethernet cannot be enabled at the same time!
option(ADD_WIFI "Add WiFi networking" OFF)
option(ADD_ETHERNET "Add Ethernet networking" ON)
option(ADD_BLUETOOTH "Add Bluetooth" OFF)
# Set LWIP_DIR below to the root path of lwIP sources when the following is set ON!
option(ADD_mDNS "Add mDNS service" OFF) 
option(ADD_MQTT "Add MQTT client API" OFF)
#
option(AddMyPlugin "Add my_plugin.c to build" OFF)

# RectaBot v1.0 hardware = RP2350B (QFN-80, 48 GPIO) + W25Q128 (16MB) flash.
# MUST be an RP2350B board (PICO_RP2350A=0) so NUM_BANK0_GPIOS=48 and the 64-bit
# DIGITAL_IN macro is compiled — otherwise inputs on GP32-47 (all limits/controls)
# read the wrong register (32-bit gpio_in) and never trigger.
# NOTE: do NOT let the VSCode Pico extension rewrite this back to "pico2" (RP2350A).
set(PICO_BOARD weact_studio_rp2350b_core CACHE STRING "Board type")

include(pico_sdk_import.cmake)

if(ADD_WIFI OR ADD_ETHERNET)
    include(networking/CMakeLists.txt)
    include(webui/CMakeLists.txt)
    if(ADD_mDNS OR ADD_MQTT)
        set(LWIP_DIR ${PICO_SDK_PATH}/lib/lwip)
        include(${LWIP_DIR}/src/Filelists.cmake)
    endif()
endif()

include(grbl/CMakeLists.txt)
include(fatfs/CMakeLists.txt)
include(motors/CMakeLists.txt)
include(trinamic/CMakeLists.txt)
include(spindle/CMakeLists.txt)
include(sdcard/CMakeLists.txt)
include(keypad/CMakeLists.txt)
include(eeprom/CMakeLists.txt)
include(fans/CMakeLists.txt)
include(bluetooth/CMakeLists.txt)
include(embroidery/CMakeLists.txt)
include(plasma/CMakeLists.txt)
include(laser/CMakeLists.txt)
include(plugins/CMakeLists.txt)
if(ADD_HPGL)
    include(hpgl/CMakeLists.txt)
endif()

project(grblHAL)
pico_sdk_init()

if(AddMyPlugin)
    add_executable(grblHAL
    main.c
    driver.c
    serial.c
    usb_serial.c
    stdio_usb_descriptors.c
    flash.c
    i2c.c
    spi.c
    sd_spi.c
    thcad2.c
    sr16_out.c
    ioports.c
    ioports_analog.c
    tmc_uart.c
    my_plugin.c
    boards/pico_cnc.c
    boards/flexihal2350.c
    boards/btt_skr_pico_10.c
    littlefs/lfs.c
    littlefs/lfs_util.c
    littlefs_hal.c
    )
else()
    add_executable(grblHAL
    main.c
    driver.c
    serial.c
    usb_serial.c
    stdio_usb_descriptors.c
    flash.c
    i2c.c
    spi.c
    sd_spi.c
    thcad2.c
    sr16_out.c
    ioports.c
    ioports_analog.c
    tmc_uart.c
    boards/pico_cnc.c
    boards/flexihal2350.c
    boards/btt_skr_pico_10.c
    littlefs/lfs.c
    littlefs/lfs_util.c
    littlefs_hal.c
    )
endif()

pico_generate_pio_header(grblHAL ${CMAKE_CURRENT_LIST_DIR}/driverPIO.pio)

if(PICO_BOARD STREQUAL "pico" OR PICO_BOARD STREQUAL "pico_w")
target_compile_definitions(grblHAL PUBLIC RP_MCU=2040)
if(PICO_SDK_VERSION_STRING VERSION_GREATER_EQUAL "2.1.1")
target_compile_definitions(grblHAL PUBLIC PICO_USE_FASTEST_SUPPORTED_CLOCK=1)
endif()
else()
target_compile_definitions(grblHAL PUBLIC RP_MCU=2350)
endif()
target_compile_definitions(grblHAL PUBLIC RP2040)
target_compile_definitions(grblHAL PUBLIC NEW_FATFS)
# N_SPINDLE must be compile-wide: grbl.h includes config.h directly (without my_machine.h),
# so a #define in my_machine.h alone leaves grbl core files at N_SPINDLE=1 and the extra
# (Modbus VFD) spindles fail to register. Set here so ALL translation units agree.
# 8 = analog PWM0 + all 7 Modbus VFD drivers (SPINDLE_ALL_VFD in my_machine.h). Only one
# is active at a time (N_SYS_SPINDLE stays 1); select it at runtime with $395.
target_compile_definitions(grblHAL PUBLIC N_SPINDLE=8)
# $10 bit 10 on by default: report the alarm CODE in the status report, not just
# the word "Alarm". A sender that meets a machine ALREADY in alarm — started after
# the fault, or restarted with the E-stop held down — never saw the `ALARM:n` line,
# because that goes out once, when the fault happens. From then on the state is all
# there is, and without this bit it does not say WHICH alarm, so the operator gets a
# red word and no procedure. Three bytes per report while alarmed, nothing otherwise.
# Compile-wide for the same reason as N_SPINDLE: the default is written in grbl
# core's settings.c, which sees config.h and never my_machine.h.
target_compile_definitions(grblHAL PUBLIC DEFAULT_REPORT_ALARM_SUBSTATE=1)
# Ethernet defaults. These are the values the board falls back to whenever NVS is
# reset — which is not a rare event: flashing a variant with a different axis or
# motor count relays the settings and wipes it (29 Jul 2026, twice in one day).
# Without them grblHAL's own defaults apply, and NETWORK_IPMODE defaults to 1 =
# DHCP: the board comes up on an address nobody knows and is simply gone off the
# network, with no way in except USB.
#
# They must be set HERE, not in my_machine.h. The W5500 driver reads NETWORK_* in
# networking/wiznet/enet.c (ethernet_settings_restore), which is compiled without
# my_machine.h — the same trap as N_SPINDLE above. What my_machine.h does set is
# the NETWORK_STA_* pair, and those are the WiFi names, read only by wifi.c. That
# is why a static IP written by hand survived only in NVS, and why the comment
# claiming the board "auto-connects at a known IP after every flash" was never
# true for Ethernet.
#
# IP/GATEWAY/MASK are spelled out even though grblHAL currently defaults to the
# same values: they are ours to guarantee, not upstream's to keep.
# Input inversion defaults, for the same reason and by the same rule as the network
# defaults below: they must describe THIS PCB, because they are what a board runs on
# the moment NVS is gone — after a variant flash, after a factory reset, out of the box.
#
# $14 = feed hold + cycle start + safety door inverted. Nothing is wired to those three
# on a normal machine, and unwired is exactly the case that matters: behind the LTV-217
# optos an open input reads ASSERTED. With grblHAL's own default of 0 the board comes up
# believing the safety door is ajar, enters STATE_SAFETY_DOOR, and the core suspends the
# line parser. It then answers '?' and every realtime byte while ignoring $I, $$, $X and
# even a bare newline — greeting on connect, then deaf. A sender reading no [AXS:] falls
# back to three axes, so the machine also appears to lose an axis.
#
# That is the 29 Jul 2026 failure, misread at the time as a corrupted settings image.
# Reflashing could never fix it, because reflashing does not touch NVS; what fixed it was
# the settings coming back. Reproduced deliberately on 30 Jul by erasing NVS on purpose:
# the board came up Door:1 / Pn:HSDP, where H, S and D are precisely the three bits below
# and P is $6.
#
# Set HERE and not in boards/rectabot_v1_map.h. That header is pulled in from driver.h,
# and grbl/settings.c — which builds the defaults table — includes hal.h and config.h and
# nothing else. A #define in the board map compiles into the driver and is invisible to
# the file that uses it: the same trap as N_SPINDLE and NETWORK_* above, and it fails
# silently, with a board that boots and looks almost right.
#
# $4 (=AXES_BITMASK), $5 and $2 already match the core's defaults, so they need nothing
# here. That is luck, not design — if upstream changes them, this is where the fix goes.
target_compile_definitions(grblHAL PUBLIC DEFAULT_CONTROL_SIGNALS_INVERT_MASK=14) # feed hold|cycle start|safety door
target_compile_definitions(grblHAL PUBLIC DEFAULT_PROBE_SIGNAL_INVERT=1)          # $6

target_compile_definitions(grblHAL PUBLIC NETWORK_HOSTNAME="rectabot")
target_compile_definitions(grblHAL PUBLIC NETWORK_IPMODE=0) # 0 = static, 1 = DHCP, 2 = AutoIP
target_compile_definitions(grblHAL PUBLIC NETWORK_IP="192.168.5.1")
target_compile_definitions(grblHAL PUBLIC NETWORK_GATEWAY="192.168.5.1")
target_compile_definitions(grblHAL PUBLIC NETWORK_MASK="255.255.255.0")
#target_compile_definitions(grblHAL PUBLIC LITTLEFS_ENABLE=1)

# N_AXIS override for build variants. Default (unset) keeps grbl core at its
# config.h default of 3 (X/Y/Z). Build a multi-axis variant by passing e.g.
# -DRECTABOT_N_AXIS=4 on the cmake command line (see scripts/build-variant.ps1).
# Must be compile-wide: grbl.h pulls only config.h, not my_machine.h — same
# rationale as N_SPINDLE above.
if(DEFINED RECTABOT_N_AXIS)
    target_compile_definitions(grblHAL PUBLIC N_AXIS=${RECTABOT_N_AXIS})
endif()

# Extra compile-wide defines for build variants (e.g. Y_GANGED=1, Y_AUTO_SQUARE=1),
# passed space-separated via -DRECTABOT_DEFINES="...". Must be compile-wide so grbl core
# (config.h only) and the driver (my_machine.h) agree on N_GANGED / N_ABC_MOTORS.
# Build identity reported in $I as [PLUGIN:RectaBot firmware v<ver> <variant> <date>].
# Passed by scripts/build-variant.ps1 from the variant's build.conf; a manual cmake
# build leaves them unset and the firmware says "dev custom" — which is the truth.
if(DEFINED RECTABOT_VARIANT)
    target_compile_definitions(grblHAL PUBLIC RECTABOT_VARIANT="${RECTABOT_VARIANT}")
endif()
if(DEFINED RECTABOT_FW_VERSION)
    target_compile_definitions(grblHAL PUBLIC RECTABOT_FW_VERSION="${RECTABOT_FW_VERSION}")
endif()

if(DEFINED RECTABOT_DEFINES)
    separate_arguments(_rb_defs UNIX_COMMAND "${RECTABOT_DEFINES}")
    foreach(_d IN LISTS _rb_defs)
        target_compile_definitions(grblHAL PUBLIC ${_d})
    endforeach()
endif()

if(ADD_WIFI)
    target_compile_definitions(grblHAL PUBLIC WIFI_ENABLE=1)
    target_compile_definitions(grblHAL PUBLIC NDEBUG)
    target_sources(grblHAL PRIVATE
     wifi.c
    )
    target_link_libraries(grblHAL PRIVATE
     pico_cyw43_arch_lwip_poll
    )
endif()

if(ADD_ETHERNET)
    target_compile_definitions(grblHAL PUBLIC ETHERNET_ENABLE=1)
    target_compile_definitions(grblHAL PUBLIC CYW43_LWIP=0)
    target_compile_definitions(grblHAL PUBLIC LWIP_NOASSERT)
    include(networking/wiznet/CMakeLists.txt)
    target_sources(grblHAL PRIVATE
     w5x00_ll_driver.c
    )
    target_link_libraries(grblHAL PRIVATE
     wiznet
     pico_lwip
     pico_lwip_nosys
    )
endif()

if(ADD_WIFI OR ADD_ETHERNET)
    target_compile_definitions(grblHAL PUBLIC WEBUI_AUTO_REPORT_INTERVAL=0)
    if(ADD_mDNS)
        target_compile_definitions(grblHAL PUBLIC LWIP_IGMP=1)
        target_compile_definitions(grblHAL PUBLIC LWIP_NUM_NETIF_CLIENT_DATA=1)
        target_compile_definitions(grblHAL PUBLIC LWIP_MDNS_RESPONDER=1)
        target_compile_definitions(grblHAL PUBLIC MDNS_MAX_SERVICES=8)
        target_compile_definitions(grblHAL PUBLIC MDNS_ENABLE=1)
        target_sources(grblHAL PRIVATE
         ${lwipmdns_SRCS}
        )
    endif()
    if(ADD_MQTT)
        target_compile_definitions(grblHAL PUBLIC MQTT_ENABLE=1)
        target_sources(grblHAL PRIVATE
         ${lwipmqtt_SRCS}
        )
        target_link_libraries(grblHAL PRIVATE
            pico_lwip_mqtt
        )
    endif()
    target_link_libraries(grblHAL PRIVATE
     networking
     webui
    )
endif()

if(ADD_BLUETOOTH)
    target_compile_definitions(grblHAL PUBLIC BLUETOOTH_ENABLE=1)
    target_compile_definitions(grblHAL PUBLIC NDEBUG)
    target_sources(grblHAL PRIVATE
     bt_native.c
    )
    target_include_directories(grblHAL PRIVATE ${PICO_SDK_PATH}/lib/btstack/src)
    target_link_libraries(grblHAL PRIVATE
     pico_btstack_classic 
     pico_btstack_ble
     pico_btstack_cyw43
    )
    if(NOT ADD_WIFI)
        target_compile_definitions(grblHAL PUBLIC CYW43_LWIP=0)
        target_link_libraries(grblHAL PRIVATE
         pico_cyw43_arch_poll
        )
    endif()
endif()

if(AddMyPlugin)
    target_sources(grblHAL PRIVATE
     my_plugin.c
    )
endif()

if(ADD_HPGL)
    target_sources(grblHAL PRIVATE
     boards/citoh_cx6000.c
    )
    target_link_libraries(grblHAL PRIVATE
     hpgl
    )
endif()

target_include_directories(grblHAL PRIVATE ${CMAKE_CURRENT_LIST_DIR})
if(PICO_PLATFORM STREQUAL "rp2040" OR PICO_BOARD STREQUAL "pico" OR PICO_BOARD STREQUAL "pico_w")
target_compile_definitions(grblHAL PUBLIC RP_MCU=2040)
target_link_libraries(grblHAL PRIVATE
 hardware_rtc
)
else()
target_compile_definitions(grblHAL PUBLIC RP_MCU=2350)
endif()

target_link_libraries(grblHAL PRIVATE
 grbl
 fatfs
 sdcard
 motors
 trinamic
 spindle
 keypad
 fans
 laser
 bluetooth
 eeprom
 plasma
 misc_plugins
 embroidery
 tinyusb_device_unmarked
 pico_stdlib
 pico_unique_id
 hardware_dma
 hardware_uart
 hardware_pio
 hardware_i2c
 hardware_spi
 hardware_gpio
 hardware_pwm
 hardware_clocks
 hardware_flash
)

pico_add_extra_outputs(grblHAL)

unset(PICO_BOARD CACHE)
unset(ADD_WIFI CACHE)
unset(ADD_ETHERNET CACHE)
unset(ADD_BLUETOOTH CACHE)
unset(ADD_HPGL CACHE)
unset(ADD_mDNS CACHE)
unset(AddMyPlugin CACHE)
