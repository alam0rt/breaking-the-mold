# The matched C++ in src/cxx, built for the host. See README.md here.
#
# translate.py rewrites each file for the PSX object layout; the sources are
# not edited. Definitions are weak: a function written in C in
# port/decomp wins, and deleting that C body switches the port to the C++ one.
set(CXX_SRC_DIR ${REPO_ROOT}/src/cxx)
set(CXX_OUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/translated)

file(GLOB CXX_SOURCES CONFIGURE_DEPENDS ${CXX_SRC_DIR}/*.cc)
file(GLOB CXX_HEADERS CONFIGURE_DEPENDS ${CXX_SRC_DIR}/*.hh)
set(CXX_TRANSLATED)
foreach(source ${CXX_SOURCES})
    get_filename_component(name ${source} NAME)
    list(APPEND CXX_TRANSLATED ${CXX_OUT_DIR}/${name})
endforeach()

add_custom_command(
    OUTPUT ${CXX_TRANSLATED}
    COMMAND ${PYTHON3} ${CMAKE_CURRENT_SOURCE_DIR}/translate.py --mods=${MOD_LIST} ${CXX_SRC_DIR} ${CXX_OUT_DIR}
    DEPENDS ${CXX_SOURCES} ${CXX_HEADERS} ${CMAKE_CURRENT_SOURCE_DIR}/translate.py
            ${CMAKE_CURRENT_SOURCE_DIR}/patches.py ${MOD_PATCHES} ${MOD_DIR}/mods.py ${PROJECT_BINARY_DIR}/mods.txt
            ${REPO_ROOT}/tools/cxx_symbols.py ${REPO_ROOT}/tools/cxx_symbols.txt
            ${REPO_ROOT}/symbol_addrs.txt
    COMMENT "Translating src/cxx for the host")

# Initialised ROM tables that only the C++ refers to.
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/rom_data.c
    COMMAND ${PYTHON3} ${CMAKE_CURRENT_SOURCE_DIR}/gen_data.py ${CXX_SRC_DIR} ${REPO_ROOT}/asm/data
            ${REPO_ROOT}/port/decomp/_autoglobals.c ${CMAKE_CURRENT_BINARY_DIR}/rom_data.c
    DEPENDS ${CXX_SOURCES} ${CXX_HEADERS} ${CMAKE_CURRENT_SOURCE_DIR}/gen_data.py
            ${REPO_ROOT}/port/decomp/_autoglobals.c)
add_library(rom_data OBJECT ${CMAKE_CURRENT_BINARY_DIR}/rom_data.c)

# Before the rule below: what the port adds has to win over the game's own.
add_subdirectory(extra)

find_program(OBJCOPY NAMES objcopy REQUIRED)
find_program(NM NAMES nm REQUIRED)
set(CMAKE_CXX_COMPILE_OBJECT ${CMAKE_CXX_COMPILE_OBJECT}
    "${CMAKE_CURRENT_SOURCE_DIR}/weaken.sh <OBJECT> ${NM} ${OBJCOPY}")

add_library(game_cxx OBJECT ${CXX_TRANSLATED})
target_include_directories(game_cxx BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(game_cxx PROPERTIES CXX_STANDARD 14 CXX_EXTENSIONS ON)
# -fpermissive: gcc 2.7.2 idioms. -fno-toplevel-reorder: the symbol aliases must
# reach the assembler before the code that uses them.
# -fno-lifetime-dse: keep stores to an object made before its constructor or at
# the end of its destructor, such as the final vtable pointer.
target_compile_options(game_cxx PRIVATE
    -fno-lifetime-dse
    -fpermissive -w -fno-threadsafe-statics -fno-toplevel-reorder)
