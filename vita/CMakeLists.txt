set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "Vita toolchain")
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
cmake_minimum_required(VERSION 3.16)


project(stk-vita-vulkan C CXX)

option(BUILD_VPK "Package eboot.bin and LiveArea assets into SuperTuxKart.vpk" ON)

set(VITA_APP_NAME "SuperTuxKart")
set(VITA_TITLEID  "STKV00093")
set(VITA_VERSION  "00.93")

# Disable desktop-only features before loading upstream CMakeLists.txt
set(BUILD_RECORDER OFF CACHE BOOL "" FORCE)
set(USE_WIIUSE OFF CACHE BOOL "" FORCE)
set(USE_SYSTEM_ANGELSCRIPT OFF CACHE BOOL "" FORCE)
set(USE_CRYPTO_OPENSSL OFF CACHE BOOL "" FORCE)
set(USE_IPV6 OFF CACHE BOOL "" FORCE)
set(USE_FRIBIDI OFF CACHE BOOL "" FORCE)
set(VITA ON CACHE BOOL "" FORCE)

include(FindPkgConfig)

set(USE_SYSTEM_SDL2 OFF CACHE BOOL "" FORCE)
set(LIBRESOLV_LIBRARY "$ENV{VITASDK}/arm-vita-eabi/lib/libSceNet_stub.a" CACHE FILEPATH "" FORCE)
set(Vulkan_INCLUDE_DIR "$ENV{VITASDK}/arm-vita-eabi/include" CACHE PATH "" FORCE)
set(Vulkan_LIBRARY "" CACHE FILEPATH "" FORCE)
set(CURL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake" CACHE PATH "" FORCE)

# Pull in upstream SuperTuxKart
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/.." stk_upstream)



target_include_directories(supertuxkart BEFORE PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include" "$ENV{VITASDK}/arm-vita-eabi/include/freetype2")
target_sources(supertuxkart PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/vita_stubs.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/vita_soft_raster.cpp")
target_compile_definitions(supertuxkart PRIVATE VITA=1 DISABLE_RPC=1)
target_link_options(supertuxkart PRIVATE "-Wl,--gc-sections")
target_link_libraries(supertuxkart
    freetype
    bz2
    SDL2
    SceDisplay_stub
    vorbisfile
    vorbis
    ogg    
    SceAudio_stub
    SceAudioIn_stub
    SceCtrl_stub
    SceTouch_stub
    SceMotion_stub
    SceHid_stub
    SceAppUtil_stub
    SceIme_stub
    ScePower_stub
    SceKernelDmacmgr_stub
    SceCommonDialog_stub
    SceSysmodule_stub
    SceNet_stub_weak
    SceNetCtl_stub_weak
    SceSsl_stub_weak
    SceHttp_stub_weak
    m
    pthread
)


# Build EBOOT.BIN
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/eboot.bin"
    COMMAND "$ENV{VITASDK}/bin/vita-elf-create" "$<TARGET_FILE:supertuxkart>" "${CMAKE_CURRENT_BINARY_DIR}/supertuxkart.velf"
    COMMAND "$ENV{VITASDK}/bin/vita-make-fself" -s "${CMAKE_CURRENT_BINARY_DIR}/supertuxkart.velf" "${CMAKE_CURRENT_BINARY_DIR}/eboot.bin"
    DEPENDS supertuxkart
    COMMENT "Creating eboot.bin from supertuxkart ELF"
    VERBATIM
)

add_custom_target(eboot ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/eboot.bin")

# Optional VPK Packaging (-DBUILD_VPK=ON / OFF)
if(BUILD_VPK)
    set(VPK_ARGS
        -s "${CMAKE_CURRENT_BINARY_DIR}/param.sfo"
        -b "${CMAKE_CURRENT_BINARY_DIR}/eboot.bin"
    )
    set(VPK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/eboot.bin")

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/icon0.png")
        list(APPEND VPK_ARGS -a "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/icon0.png=sce_sys/icon0.png")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/pic0.png")
        list(APPEND VPK_ARGS -a "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/pic0.png=sce_sys/pic0.png")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/bg.png")
        list(APPEND VPK_ARGS -a "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/bg.png=sce_sys/livearea/contents/bg.png")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/startup.png")
        list(APPEND VPK_ARGS -a "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/startup.png=sce_sys/livearea/contents/startup.png")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/template.xml")
        list(APPEND VPK_ARGS -a "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/livearea/contents/template.xml=sce_sys/livearea/contents/template.xml")
    endif()

    set(PACK_DATA_DIR "${CMAKE_CURRENT_BINARY_DIR}/data")
    file(MAKE_DIRECTORY "${PACK_DATA_DIR}")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../data")
        file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/../data/" DESTINATION "${PACK_DATA_DIR}")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../stk-assets")
        file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/../stk-assets/" DESTINATION "${PACK_DATA_DIR}" PATTERN ".svn" EXCLUDE)
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../stk-assets")
        file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/../../stk-assets/" DESTINATION "${PACK_DATA_DIR}" PATTERN ".svn" EXCLUDE)
    endif()
    list(APPEND VPK_ARGS -a "${PACK_DATA_DIR}=data")

    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/SuperTuxKart.vpk"
        COMMAND "$ENV{VITASDK}/bin/vita-mksfoex" -d ATTRIBUTE=32768 -s "TITLE_ID=${VITA_TITLEID}" -s "APP_VER=${VITA_VERSION}" "${VITA_APP_NAME}" "${CMAKE_CURRENT_BINARY_DIR}/param.sfo"
        COMMAND "$ENV{VITASDK}/bin/vita-pack-vpk" ${VPK_ARGS} "${CMAKE_CURRENT_BINARY_DIR}/SuperTuxKart.vpk"
        DEPENDS ${VPK_DEPENDS}
        COMMENT "Packaging SuperTuxKart.vpk"
        VERBATIM
    )

    add_custom_target(vpk ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/SuperTuxKart.vpk")
endif()
