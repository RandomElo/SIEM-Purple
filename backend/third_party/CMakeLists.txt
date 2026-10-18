# Third-party code, shared: change it only with everyone's agreement.
add_library(mongoose STATIC mongoose/mongoose.c)
# Vendored as is: its warnings are not ours to fix.
target_compile_options(mongoose PRIVATE -w)
target_include_directories(mongoose SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/mongoose)
