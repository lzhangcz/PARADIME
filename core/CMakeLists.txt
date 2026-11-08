include(${CMAKE_CURRENT_SOURCE_DIR}/sources.cmake)

add_library(paradime_core STATIC ${PARADIME_CORE_SOURCES} ${PARADIME_CORE_DEFAULT_SEAM_SOURCES})
add_library(paradime::core ALIAS paradime_core)

target_include_directories(paradime_core PUBLIC include)

set_target_properties(
    paradime_core
    PROPERTIES C_STANDARD ${PARADIME_C_STANDARD}
               C_STANDARD_REQUIRED ON
               C_EXTENSIONS OFF)

paradime_apply_warnings(paradime_core)
