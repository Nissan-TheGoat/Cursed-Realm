cmake_minimum_required(VERSION 3.11)

project(cursed_realm C)

add_executable(cursed_realm main.c)

target_link_libraries(cursed_realm PRIVATE
    pspgu
    pspgum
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
