# iBook Sound (fork): the extension's PowerPC code only. build-sound.sh (one level up) runs this, then Rez, the
# custom icon and the checks. Bruno's own CMakeLists.txt (MacOS9-Audio 584e992) builds the same library with the
# same flags and libraries, plus test applications, which the fork does not carry.
cmake_minimum_required(VERSION 3.13)
project(iBookSoundFork C)
set(CMAKE_C_STANDARD 99)
add_compile_options(-Wno-multichar -Wall)

add_library(iBookSoundLib SHARED extension/output.c)
set_target_properties(iBookSoundLib PROPERTIES
    LINK_FLAGS "-Wl,-eMainRD -Wl,-bE:${CMAKE_CURRENT_SOURCE_DIR}/extension/output.exp"
    LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/extension/output.exp")
target_link_libraries(iBookSoundLib NameRegistryLib DriverServicesLib SoundLib InterfaceLib)
add_custom_command(OUTPUT iBookSound.pef
    COMMAND ${MAKE_PEF} libiBookSoundLib.so -o iBookSound.pef
    DEPENDS iBookSoundLib)
add_custom_target(iBookSoundPef ALL DEPENDS iBookSound.pef)
