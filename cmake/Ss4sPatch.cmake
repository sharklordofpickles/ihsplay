# SS4S webOS 5 NDL PTS patch.
#
# The pinned SS4S NDL backend passes PTS 0 to NDL_DirectAudioPlay and NDL_DirectVideoPlay.
# NDL expects milliseconds elapsed since NDL_DirectMediaLoad so it can pace video against
# the primed audio plane. Passing 0 makes playback freeze or tear on webOS TVs.
#
# The ss4s submodule is kept read-only. The pinned base is copied to an isolated build-tree
# directory, checked against the pinned commit when git metadata is available, and patched there.
# Any drift in the base or in the patch fails the configure step.
# See docs/DEPENDENCIES.md for provenance and the revert procedure.

set(SS4S_PATCH_BASE_COMMIT "944470d21e6104cdb43d2d55a02c439a6b841430")
set(SS4S_PATCH_FILE "${CMAKE_CURRENT_LIST_DIR}/patches/ss4s-ndl-webos5-pts.patch")
set(SS4S_PATCH_SHA256 "def52386e333820eff01e6508a4ea54bc8e056a7fc7eaf8795a5b4b0b192efb9")
set(SS4S_PATCH_BASE_DIR "${CMAKE_SOURCE_DIR}/third_party/ss4s")
set(SS4S_PATCH_SOURCE_DIR "${CMAKE_BINARY_DIR}/ss4s-patched")

if (NOT EXISTS "${SS4S_PATCH_FILE}")
    message(FATAL_ERROR "ss4s patch file is missing: ${SS4S_PATCH_FILE}")
endif ()
file(SHA256 "${SS4S_PATCH_FILE}" _ss4s_patch_actual_sha256)
if (NOT "${_ss4s_patch_actual_sha256}" STREQUAL "${SS4S_PATCH_SHA256}")
    message(FATAL_ERROR
            "ss4s patch hash mismatch: expected ${SS4S_PATCH_SHA256}, got ${_ss4s_patch_actual_sha256}")
endif ()

find_package(Git)
if (NOT GIT_EXECUTABLE)
    message(FATAL_ERROR "git is required to apply the ss4s NDL PTS patch")
endif ()

if (EXISTS "${SS4S_PATCH_BASE_DIR}/.git")
    execute_process(
            COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
            WORKING_DIRECTORY "${SS4S_PATCH_BASE_DIR}"
            RESULT_VARIABLE _ss4s_head_result
            OUTPUT_VARIABLE _ss4s_head
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
    if (NOT _ss4s_head_result EQUAL 0)
        message(FATAL_ERROR "failed to read the ss4s submodule commit in ${SS4S_PATCH_BASE_DIR}")
    endif ()
    if (NOT "${_ss4s_head}" STREQUAL "${SS4S_PATCH_BASE_COMMIT}")
        message(FATAL_ERROR
                "ss4s submodule is at ${_ss4s_head}, but the NDL PTS patch is pinned to "
                "${SS4S_PATCH_BASE_COMMIT}; review cmake/patches/ss4s-ndl-webos5-pts.patch")
    endif ()
else ()
    message(STATUS "ss4s submodule has no git metadata; relying on patch context checks for drift")
endif ()

file(REMOVE_RECURSE "${SS4S_PATCH_SOURCE_DIR}")
file(COPY "${SS4S_PATCH_BASE_DIR}/" DESTINATION "${SS4S_PATCH_SOURCE_DIR}" PATTERN ".git*" EXCLUDE)
file(REMOVE "${SS4S_PATCH_SOURCE_DIR}/.git")

# The patched copy lives inside the build tree, which is often inside the enclosing git worktree.
# Stop git from discovering that repository; otherwise git apply treats the paths as relative to
# the top-level working tree and silently skips the copy.
set(_ss4s_git_env "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${CMAKE_BINARY_DIR}")

execute_process(
        COMMAND ${_ss4s_git_env} "${GIT_EXECUTABLE}" apply --check --whitespace=nowarn "${SS4S_PATCH_FILE}"
        WORKING_DIRECTORY "${SS4S_PATCH_SOURCE_DIR}"
        RESULT_VARIABLE _ss4s_check_result
        ERROR_VARIABLE _ss4s_check_error)
if (NOT _ss4s_check_result EQUAL 0)
    message(FATAL_ERROR
            "ss4s NDL PTS patch does not apply to the pinned base; base drift detected:\n${_ss4s_check_error}")
endif ()
execute_process(
        COMMAND ${_ss4s_git_env} "${GIT_EXECUTABLE}" apply --whitespace=nowarn "${SS4S_PATCH_FILE}"
        WORKING_DIRECTORY "${SS4S_PATCH_SOURCE_DIR}"
        RESULT_VARIABLE _ss4s_apply_result
        ERROR_VARIABLE _ss4s_apply_error)
if (NOT _ss4s_apply_result EQUAL 0)
    message(FATAL_ERROR "failed to apply the ss4s NDL PTS patch:\n${_ss4s_apply_error}")
endif ()
file(READ "${SS4S_PATCH_SOURCE_DIR}/modules/webos/ndl/webos5/ndl_common.h" _ss4s_patched_common)
string(FIND "${_ss4s_patched_common}" "SS4S_NDL_webOS5_GetPts" _ss4s_pts_declaration)
if (_ss4s_pts_declaration EQUAL -1)
    message(FATAL_ERROR "ss4s NDL PTS patch did not add the GetPts declaration")
endif ()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${SS4S_PATCH_FILE}")
message(STATUS "Applied ss4s NDL webOS 5 PTS patch in ${SS4S_PATCH_SOURCE_DIR}")
