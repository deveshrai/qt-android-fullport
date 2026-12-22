# llama.cpp 1.2.0 (MIT, see LICENSE): libllama and ggml's CPU backend only, for the
# Assistant's built-in engine. The sources are as released; this file replaces the
# project's own build, which brings tools, tests and servers this app doesn't use.
set(GGML_METAL OFF CACHE BOOL "" FORCE)
set(GGML_BLAS OFF CACHE BOOL "" FORCE)
set(GGML_OPENMP OFF CACHE BOOL "" FORCE)
set(GGML_NATIVE OFF CACHE BOOL "" FORCE)
set(GGML_CCACHE OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF)
add_subdirectory(ggml EXCLUDE_FROM_ALL)

file(GLOB LLAMA_SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB LLAMA_MODEL_SOURCES CONFIGURE_DEPENDS src/models/*.cpp)
add_library(llama STATIC EXCLUDE_FROM_ALL ${LLAMA_SOURCES} ${LLAMA_MODEL_SOURCES})
# The model builders (one file each) compile together, as llama.cpp's own build does.
set_target_properties(llama PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 16)
set_source_files_properties(${LLAMA_SOURCES} PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
target_include_directories(llama PRIVATE src PUBLIC include)
target_compile_features(llama PRIVATE cxx_std_17)
target_link_libraries(llama PUBLIC ggml)
find_package(Threads REQUIRED)
target_link_libraries(llama PRIVATE Threads::Threads)

# Always optimised: unoptimised, a model writes a word every few seconds.
foreach(t llama ggml ggml-base ggml-cpu)
    target_compile_options(${t} PRIVATE $<$<CONFIG:Debug>:-O3>)
endforeach()
