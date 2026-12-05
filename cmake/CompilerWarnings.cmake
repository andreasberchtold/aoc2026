# Sensible warning levels for our own targets (Qt headers are treated as
# system headers by CMake, so they do not produce warnings).
function(aoc_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4             # high warning level
            /permissive-    # strict standard conformance
            /utf-8          # source and execution charset are UTF-8
            /Zc:__cplusplus # report the real C++ version in __cplusplus
        )
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow
        )
    endif()
endfunction()
