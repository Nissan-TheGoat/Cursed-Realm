cmake_minimum_required(VERSION 3.11)

project(cursed_realm C)

add_executable(cursed_realm main.c)

# GUM uses GU internally, so link GUM before GU for static-library resolution.
target_link_libraries(cursed_realm PRIVATE
    pspgum
    pspgu
    pspge
    pspdisplay
    pspctrl
    pspkernel
    m
)

create_pbp_file(
    TARGET cursed_realm
    TITLE "Cursed Realm 3D"
    VERSION 01.00
)
