set(CURL_FOUND TRUE)
set(CURL_INCLUDE_DIRS "$ENV{VITASDK}/arm-vita-eabi/include")
set(CURL_LIBRARIES
    "$ENV{VITASDK}/arm-vita-eabi/lib/libcurl.a"
    "$ENV{VITASDK}/arm-vita-eabi/lib/libzstd.a"
    "$ENV{VITASDK}/arm-vita-eabi/lib/libssl.a"
    "$ENV{VITASDK}/arm-vita-eabi/lib/libcrypto.a"
    "$ENV{VITASDK}/arm-vita-eabi/lib/libz.a"
)
if(NOT TARGET CURL::libcurl)
    add_library(CURL::libcurl UNKNOWN IMPORTED)
    set_target_properties(CURL::libcurl PROPERTIES
        IMPORTED_LOCATION "$ENV{VITASDK}/arm-vita-eabi/lib/libcurl.a"
        INTERFACE_INCLUDE_DIRECTORIES "${CURL_INCLUDE_DIRS}"
        INTERFACE_LINK_LIBRARIES "${CURL_LIBRARIES}"
    )
endif()
