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
    elseif(CMAKE_C_COMPILER_ID STREQUAL "TI")
        # The C2000 compiler has its own diagnostic spelling.
        # --diag_warning=225 promotes implicit function declarations, which
        # this compiler otherwise accepts quietly. Applied per target, so the
        # third-party driverlib that milestone 6b introduces will not inherit
        # this strictness.
        #
        # --strict_ansi is deliberately NOT listed here: CMake already emits
        # it from the C_EXTENSIONS OFF property that core/CMakeLists.txt sets,
        # and it was confirmed present in the generated flags before this plan
        # was written. Adding it again would only duplicate a flag and hide
        # where the strictness actually comes from.
        target_compile_options(
            ${target}
            PRIVATE --diag_warning=225
                    --display_error_number
                    $<$<BOOL:${PARADIME_WARNINGS_AS_ERRORS}>:--emit_warnings_as_errors>)
    endif()
endfunction()
