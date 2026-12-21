# glfw (static)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "GLFW only")
set(GLFW_INSTALL    OFF CACHE BOOL "GLFW only")
set(GLFW_LIBRARY_TYPE "STATIC")
add_subdirectory(${OKAY_VENDOR_DIR}/glfw ${CMAKE_CURRENT_BINARY_DIR}/glfw)

file(GLOB PLATFORM_SRC CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/*.cpp)
file(GLOB PLATFORM_HDR CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/*.hpp)


# okay_platform is a real STATIC lib created in platform/CMakeLists.txt
target_sources(okay_platform PRIVATE
  ${PLATFORM_SRC}
  ${PLATFORM_HDR}
)

target_include_directories(okay_platform PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}
  ${OKAY_PARENT_DIR}
  ${OKAY_PARENT_DIR}/include
  ${OKAY_VENDOR_DIR}
)


# add the glfw_backend of imgui to the imgui library
target_sources(imgui PRIVATE
  ${OKAY_VENDOR_DIR}/imgui/backends/imgui_impl_glfw.cpp
)


target_compile_options(imgui PRIVATE
    -fPIC
)

# link imgui with glfw
target_link_libraries(imgui PRIVATE
  glfw
)

# link low-level deps INTO the platform lib
target_link_libraries(okay_platform PUBLIC
  glfw
  imgui
)
