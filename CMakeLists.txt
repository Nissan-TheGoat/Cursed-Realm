cmake_minimum_required(VERSION 3.11)

project(cursed_realm C)

add_executable(cursed_realm main.c)

target_link_libraries(cursed_realm PRIVATE
    pspdebug
    pspdisplay
    pspctrl
    pspge
)

create_pbp_file(
    TARGET cursed_realm
    TITLE "Cursed Realm"
    VERSION 01.00
)
