# Trackpad Driver (fork): the driver's PowerPC code only. build-trackpad.sh runs this, then Rez, the custom icon and the
# checks. Bruno's own CMakeLists.txt (in github.com/brunocastello/MacOS9-Trackpad) builds the same library with the same
# flags, plus the control panel and a log program; it takes the Cursor Device Manager's glue from Apple's libraries, which
# here is Retro68's own library of it.
#   HOOK_DIR       where hook_blob.inc is: the 68K scrolling code as bytes, made by build-trackpad.sh
#   DRIVER_DIR     the folder of the driver.c to build (fork/driver; the QEMU test also builds Bruno's unchanged one)
#   DRIVER_SOURCE  that driver.c, or the QEMU test's wrapper around it (test/emulator/qemu_driver.c)
cmake_minimum_required(VERSION 3.13)
project(TrackpadDriverFork C)
set(CMAKE_C_STANDARD 99)
add_compile_options(-Wno-multichar -Wall -Wno-unknown-pragmas)      # Bruno's "#pragma unused"

set(DRIVER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/fork/driver" CACHE PATH "the driver's folder")
set(DRIVER_SOURCE "${DRIVER_DIR}/driver.c" CACHE FILEPATH "the source to compile")

add_library(TrackpadDriverLib SHARED ${DRIVER_SOURCE})
target_include_directories(TrackpadDriverLib PRIVATE ${HOOK_DIR} ${DRIVER_DIR})
set_target_properties(TrackpadDriverLib PROPERTIES
    LINK_FLAGS "-Wl,-bE:${DRIVER_DIR}/driver.exp"
    LINK_DEPENDS "${DRIVER_DIR}/driver.exp")
target_link_libraries(TrackpadDriverLib CursorDevicesGlue InterfaceLib)
add_custom_command(OUTPUT TrackpadDriver.pef
    COMMAND ${MAKE_PEF} libTrackpadDriverLib.so -o TrackpadDriver.pef
    DEPENDS TrackpadDriverLib)
add_custom_target(TrackpadDriverPef ALL DEPENDS TrackpadDriver.pef)
