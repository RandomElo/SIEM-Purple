# Third-party code, shared: change it only with everyone's agreement.

# mongoose is downloaded at configure time instead of being vendored. Each file
# is pinned to tag 7.23 by its SHA-256: CMake stops if the download differs.
set(MONGOOSE_DIR ${CMAKE_BINARY_DIR}/_deps/mongoose-7.23)

function(mongoose_download url sha256)
  get_filename_component(name ${url} NAME)
  # A cached copy is reused only if it still has the pinned hash.
  if(EXISTS ${MONGOOSE_DIR}/${name})
    file(SHA256 ${MONGOOSE_DIR}/${name} cached)
    if(cached STREQUAL sha256)
      return()
    endif()
    message(STATUS "mongoose: ${name} changed in the cache, downloading it again")
  endif()
  file(DOWNLOAD ${url} ${MONGOOSE_DIR}/${name}
    EXPECTED_HASH SHA256=${sha256} TLS_VERIFY ON STATUS status)
  list(GET status 0 code)
  if(NOT code EQUAL 0)
    file(REMOVE ${MONGOOSE_DIR}/${name})
    message(FATAL_ERROR "mongoose: cannot download ${name}: ${status}")
  endif()
endfunction()

mongoose_download(https://raw.githubusercontent.com/cesanta/mongoose/7.23/mongoose.c
  651d514ee52761c26af774d74e91346bf150c915120d967ec4332a69ea1600f5)
mongoose_download(https://raw.githubusercontent.com/cesanta/mongoose/7.23/mongoose.h
  0ee23157099964b7ca1c7bf3e02b1b8250cbd7838a6938fed63726e720f70b0b)

add_library(mongoose STATIC ${MONGOOSE_DIR}/mongoose.c)
# Third-party code as is: its warnings are not ours to fix.
target_compile_options(mongoose PRIVATE -w)
target_include_directories(mongoose SYSTEM PUBLIC ${MONGOOSE_DIR})
