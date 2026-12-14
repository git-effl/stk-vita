set(OPENGL_FOUND TRUE)
set(OpenGL_FOUND TRUE)
set(OPENGL_INCLUDE_DIR "$ENV{VITASDK}/arm-vita-eabi/include")
set(OPENGL_LIBRARIES "$ENV{VITASDK}/arm-vita-eabi/lib/libvkvita.a")
if(NOT TARGET OpenGL::GL)
    add_library(OpenGL::GL UNKNOWN IMPORTED)
    set_target_properties(OpenGL::GL PROPERTIES
        IMPORTED_LOCATION "${OPENGL_LIBRARIES}"
        INTERFACE_INCLUDE_DIRECTORIES "${OPENGL_INCLUDE_DIR}"
    )
endif()
