# Keep commons' imported targets and install rules; substitute only source pins
# in build-tree copies. Fail on recipe drift instead of silently falling back.
set(webos_modules "${CMAKE_CURRENT_BINARY_DIR}/webos-modules")
file(MAKE_DIRECTORY "${webos_modules}")
list(PREPEND CMAKE_MODULE_PATH "${webos_modules}")

function(webos_recipe name pattern replacement)
    set(source "${CMAKE_CURRENT_SOURCE_DIR}/third_party/commons/cmake/External${name}.cmake")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
    file(READ "${source}" recipe)
    string(REGEX REPLACE "${pattern}" "${replacement}" pinned "${recipe}")
    if(pinned STREQUAL recipe)
        message(FATAL_ERROR "Review changed commons recipe: ${source}")
    endif()
    file(WRITE "${webos_modules}/External${name}.cmake" "${pinned}")
endfunction()

function(webos_recipe_patch name pattern replacement)
    set(pinned_file "${webos_modules}/External${name}.cmake")
    file(READ "${pinned_file}" recipe)
    string(REGEX REPLACE "${pattern}" "${replacement}" patched "${recipe}")
    if(patched STREQUAL recipe)
        message(FATAL_ERROR "Review changed commons recipe: ${pinned_file}")
    endif()
    file(WRITE "${pinned_file}" "${patched}")
endfunction()

webos_recipe(MbedTLS "URL [^ \n]+"
    "URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.7/mbedtls-3.6.7.tar.bz2
        URL_HASH SHA256=a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6
        CMAKE_CACHE_ARGS -DMBEDTLS_FATAL_WARNINGS:BOOL=OFF")
# protobuf-c 1.5.2 is not used: its build-cmake tree requires a host C++
# protobuf/protoc at configure time even with BUILD_PROTOC=OFF. ihslib needs
# only >=1.3, so pin the commons version with a verified archive hash.
webos_recipe(ProtobufC "URL [^ \n]+"
    "URL https://github.com/protobuf-c/protobuf-c/releases/download/v1.4.1/protobuf-c-1.4.1.tar.gz
        URL_HASH SHA256=4cc4facd508172f3e0a4d3a8736225d472418aee35b4ad053384b137b220339f")
webos_recipe(OPUS "URL [^ \n]+\n +URL_HASH [^ \n]+"
    "URL https://downloads.xiph.org/releases/opus/opus-1.6.1.tar.gz
        URL_HASH SHA256=6ffcb593207be92584df15b32466ed64bbec99109f007c82205f0194572411a1")
# opus 1.6.1's CMake adds its ARM DNN dispatch table whenever NEON intrinsics
# are enabled but misses the DNN sources (wrong lpcnet_sources.mk variable
# name), leaving libopus.so with unresolved symbols. Use the recipe's own
# pure-C fallback on every toolchain until that upstream build is fixed.
webos_recipe_patch(OPUS "set\\(OPUS_DISABLE_INTRINSICS OFF\\)"
    "set(OPUS_DISABLE_INTRINSICS ON)")
webos_recipe(INIH "URL [^ \n]+"
    "URL https://github.com/benhoyt/inih/archive/refs/tags/r63.tar.gz
            URL_HASH SHA256=5d7967de62c5bfdc4f9f5ab06ce44c9e498bae021c7dac5792c0696e76aa9963")
webos_recipe(WebOSUserland "GIT_TAG main" "GIT_TAG 00a5f8721e15d5c10030b99b2f3e73e0c527bcce")
