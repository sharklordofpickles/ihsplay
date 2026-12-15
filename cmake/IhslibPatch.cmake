# ihslib PR #4: "Authentication with PIN generation and handshake" (unmerged).
#
# Current Steam hosts reject the old key-escrow-only pairing with AuthorizationFailed. PR #4 adds the
# X25519 key exchange that Steam Link uses and a per-host negotiated secret key.
#
# The core submodule is kept read-only. Instead, the pinned base is copied to an isolated build-tree
# directory, checked against the pinned commit when git metadata is available, and patched there.
# Any drift in the base or in the patch fails the configure step.
# See docs/DEPENDENCIES.md for provenance and the revert procedure.

set(IHSLIB_PATCH_BASE_COMMIT "1881b9a05f2033a9e9c41252515e96b8af8185cf")
set(IHSLIB_PATCH_FILE "${CMAKE_CURRENT_LIST_DIR}/patches/ihslib-pr4.patch")
set(IHSLIB_PATCH_SHA256 "8db6933b336cc42b455b798e53f9532ff6586418e973f4448e9e2fdbe8d122d1")
set(IHSLIB_PATCH_BASE_DIR "${CMAKE_SOURCE_DIR}/core")
set(IHSLIB_SOURCE_DIR "${CMAKE_BINARY_DIR}/ihslib-patched")

if (NOT EXISTS "${IHSLIB_PATCH_FILE}")
    message(FATAL_ERROR "ihslib patch file is missing: ${IHSLIB_PATCH_FILE}")
endif ()
file(SHA256 "${IHSLIB_PATCH_FILE}" _ihslib_patch_actual_sha256)
if (NOT "${_ihslib_patch_actual_sha256}" STREQUAL "${IHSLIB_PATCH_SHA256}")
    message(FATAL_ERROR
            "ihslib patch hash mismatch: expected ${IHSLIB_PATCH_SHA256}, got ${_ihslib_patch_actual_sha256}")
endif ()

find_package(Git)
if (NOT GIT_EXECUTABLE)
    message(FATAL_ERROR "git is required to apply the ihslib pairing patch")
endif ()

if (EXISTS "${IHSLIB_PATCH_BASE_DIR}/.git")
    execute_process(
            COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
            WORKING_DIRECTORY "${IHSLIB_PATCH_BASE_DIR}"
            RESULT_VARIABLE _ihslib_head_result
            OUTPUT_VARIABLE _ihslib_head
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
    if (NOT _ihslib_head_result EQUAL 0)
        message(FATAL_ERROR "failed to read the ihslib submodule commit in ${IHSLIB_PATCH_BASE_DIR}")
    endif ()
    if (NOT "${_ihslib_head}" STREQUAL "${IHSLIB_PATCH_BASE_COMMIT}")
        message(FATAL_ERROR
                "ihslib submodule is at ${_ihslib_head}, but the pairing patch is pinned to "
                "${IHSLIB_PATCH_BASE_COMMIT}; review cmake/patches/ihslib-pr4.patch")
    endif ()
else ()
    message(STATUS "ihslib submodule has no git metadata; relying on patch context checks for drift")
endif ()

file(REMOVE_RECURSE "${IHSLIB_SOURCE_DIR}")
file(COPY "${IHSLIB_PATCH_BASE_DIR}/" DESTINATION "${IHSLIB_SOURCE_DIR}" PATTERN ".git*" EXCLUDE)
file(REMOVE "${IHSLIB_SOURCE_DIR}/.git")

# The patched copy lives inside the build tree, which is often inside the enclosing git worktree.
# Stop git from discovering that repository; otherwise git apply treats the paths as relative to
# the top-level working tree and silently skips the copy.
set(_ihslib_git_env "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${CMAKE_BINARY_DIR}")

execute_process(
        COMMAND ${_ihslib_git_env} "${GIT_EXECUTABLE}" apply --check --whitespace=nowarn "${IHSLIB_PATCH_FILE}"
        WORKING_DIRECTORY "${IHSLIB_SOURCE_DIR}"
        RESULT_VARIABLE _ihslib_check_result
        ERROR_VARIABLE _ihslib_check_error)
if (NOT _ihslib_check_result EQUAL 0)
    message(FATAL_ERROR
            "ihslib pairing patch does not apply to the pinned base; base drift detected:\n${_ihslib_check_error}")
endif ()
execute_process(
        COMMAND ${_ihslib_git_env} "${GIT_EXECUTABLE}" apply --whitespace=nowarn "${IHSLIB_PATCH_FILE}"
        WORKING_DIRECTORY "${IHSLIB_SOURCE_DIR}"
        RESULT_VARIABLE _ihslib_apply_result
        ERROR_VARIABLE _ihslib_apply_error)
if (NOT _ihslib_apply_result EQUAL 0)
    message(FATAL_ERROR "failed to apply the ihslib pairing patch:\n${_ihslib_apply_error}")
endif ()
if (NOT EXISTS "${IHSLIB_SOURCE_DIR}/src/client/authorization_kx.c")
    message(FATAL_ERROR "ihslib pairing patch did not create the expected key exchange source file")
endif ()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${IHSLIB_PATCH_FILE}")
message(STATUS "Applied ihslib PR #4 pairing patch in ${IHSLIB_SOURCE_DIR}")
