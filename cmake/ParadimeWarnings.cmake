option(PARADIME_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

# Canonical warning set, applied to every paradime target (never to
# third-party code such as GoogleTest).
function(paradime_apply_warnings target)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(
            ${target}
            PRIVATE -Wall
                    -Wextra
                    -Wpedantic
                    -Wconversion
                    -Wshadow
                    -Wundef
                    $<$<BOOL:${PARADIME_WARNINGS_AS_ERRORS}>:-Werror>)
    endif()
endfunction()
