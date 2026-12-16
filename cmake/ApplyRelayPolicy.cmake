# Reconfiguring a populated build may run the patch step again.
find_package(Git REQUIRED)
function(apply_patch directory patch)
    set(patch "${CMAKE_CURRENT_LIST_DIR}/${patch}")
    execute_process(COMMAND "${GIT_EXECUTABLE}" apply --ignore-space-change --reverse --check "${patch}"
        WORKING_DIRECTORY "${directory}" RESULT_VARIABLE applied ERROR_QUIET)
    if(NOT applied EQUAL 0)
        execute_process(COMMAND "${GIT_EXECUTABLE}" apply --ignore-space-change "${patch}"
            WORKING_DIRECTORY "${directory}" COMMAND_ERROR_IS_FATAL ANY)
    endif()
endfunction()

apply_patch("${SOURCE_DIR}/deps/libjuice" libjuice-relay-policy.patch)
apply_patch("${SOURCE_DIR}" libdatachannel-relay-policy.patch)
