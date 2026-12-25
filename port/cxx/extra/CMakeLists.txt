# The port's own C++ and that of the mods: written like src/cxx and translated in the same way, but
# its definitions are ordinary ones, so they replace the game's.
set(EXTRA_OUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/translated)
file(GLOB EXTRA_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cc)
list(APPEND EXTRA_SOURCES ${MOD_GAME_SRC})
file(GLOB MOD_HEADERS CONFIGURE_DEPENDS ${REPO_ROOT}/mods/*/include/*.hh)
set(EXTRA_TRANSLATED)
foreach(source ${EXTRA_SOURCES})
    get_filename_component(name ${source} NAME)
    list(APPEND EXTRA_TRANSLATED ${EXTRA_OUT_DIR}/${name})
endforeach()

add_custom_command(
    OUTPUT ${EXTRA_TRANSLATED}
    COMMAND ${PYTHON3} ${CMAKE_CURRENT_SOURCE_DIR}/../translate.py ${CXX_SRC_DIR} ${EXTRA_OUT_DIR} ${EXTRA_SOURCES}
    DEPENDS ${EXTRA_SOURCES} ${CXX_HEADERS} ${MOD_HEADERS} ${CMAKE_CURRENT_SOURCE_DIR}/../translate.py
            ${REPO_ROOT}/tools/cxx_symbols.py ${REPO_ROOT}/tools/cxx_symbols.txt
            ${REPO_ROOT}/symbol_addrs.txt
    COMMENT "Translating port/cxx/extra and the mods for the host")

add_library(game_cxx_extra OBJECT ${EXTRA_TRANSLATED})
target_include_directories(game_cxx_extra BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
set_target_properties(game_cxx_extra PROPERTIES CXX_STANDARD 14 CXX_EXTENSIONS ON)
target_compile_options(game_cxx_extra PRIVATE     # as for the game's own files
    -fno-lifetime-dse
    -fpermissive -w -fno-threadsafe-statics -fno-toplevel-reorder)
