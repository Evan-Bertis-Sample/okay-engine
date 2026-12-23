# okay/rhi

file(GLOB OKAY_RHI_SOURCES ${CMAKE_CURRENT_LIST_DIR}/*.cpp)
file(GLOB OKAY_RHI_HEADERS ${CMAKE_CURRENT_LIST_DIR}/*.hpp)

target_sources(okay_rhi PRIVATE
    ${OKAY_RHI_SOURCES}
    ${OKAY_RHI_HEADERS}
)

target_include_directories(okay_rhi
  PUBLIC ${OKAY_PARENT_DIR}
  PUBLIC ${OKAY_PARENT_DIR}/include
  PRIVATE ${VULKAN_SDK_HEADERS}
)


target_compile_definitions(okay_rhi PUBLIC
    ${VULKAN_COMPILE_FLAGS}
)

target_link_libraries(okay_rhi
    PRIVATE okay_platform okay_util glm
    PUBLIC Vulkan::Headers
)

# TODO: link backend implementtation based on target
file(GLOB_RECURSE OKAY_RHI_BACKEND_SOURCES ${CMAKE_CURRENT_LIST_DIR}/vulkan/*.cpp)
file(GLOB_RECURSE OKAY_RHI_BACKEND_HEADERS ${CMAKE_CURRENT_LIST_DIR}/vulkan/*.hpp)

target_sources(okay_rhi PRIVATE
    ${OKAY_RHI_BACKEND_SOURCES}
    ${OKAY_RHI_BACKEND_HEADERS}
)
