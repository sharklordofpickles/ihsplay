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
set(IHSLIB_PATCH_BASE_DIR "${CMAKE_SOURCE_DIR}/core")
set(IHSLIB_SOURCE_DIR "${CMAKE_BINARY_DIR}/ihslib-patched")

find_package(Git REQUIRED)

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
                "ihslib submodule is at ${_ihslib_head}, but patches require ${IHSLIB_PATCH_BASE_COMMIT}")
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

function(ihslib_apply_patch name sha256 expected_file)
    set(patch "${CMAKE_CURRENT_LIST_DIR}/patches/${name}")
    file(SHA256 "${patch}" actual)
    if (NOT "${actual}" STREQUAL "${sha256}")
        message(FATAL_ERROR "${name} hash mismatch: expected ${sha256}, got ${actual}")
    endif ()
    foreach (flag "--check" "")
        execute_process(
                COMMAND ${_ihslib_git_env} "${GIT_EXECUTABLE}" apply ${flag} --whitespace=nowarn "${patch}"
                WORKING_DIRECTORY "${IHSLIB_SOURCE_DIR}"
                RESULT_VARIABLE result
                ERROR_VARIABLE error)
        if (NOT result EQUAL 0)
            message(FATAL_ERROR "git apply ${flag} failed for ${name}:\n${error}")
        endif ()
    endforeach ()
    if (NOT EXISTS "${IHSLIB_SOURCE_DIR}/${expected_file}")
        message(FATAL_ERROR "${name} did not create ${expected_file}")
    endif ()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${patch}")
    message(STATUS "Applied ${name} in ${IHSLIB_SOURCE_DIR}")
endfunction()

ihslib_apply_patch(ihslib-pr4.patch
        8db6933b336cc42b455b798e53f9532ff6586418e973f4448e9e2fdbe8d122d1
        src/client/authorization_kx.c)
ihslib_apply_patch(ihslib-window-resync.patch
        70af5944a9164d3f7cdf5b8593a9fa694e34d824fd91449aeae4828d6f809f22
        tests/session/test_packets_window.c)
if (TARGET_WEBOS)
    ihslib_apply_patch(ihslib-webos-uhd.patch
            e8e4ed31e4aef79db8a8f2f52b4f6606f73b8a69bb9832805f974d5d66d3cbb8
            src/session/channels/ch_control_negotiation.c)
    ihslib_apply_patch(ihslib-webos-perf.patch
            58e8f5356a34d0d1491a9114244cd3ef4e3e19cb889999a50ff5c6dbf6981f04
            include/ihslib/measure.h)
    ihslib_apply_patch(ihslib-webos-codecs.patch
            972d27d30ec9525686a94f886d81b2331aef22349b8e8dfd2da9866af5fe1010
            src/session/channels/video_caps.h)
endif ()
