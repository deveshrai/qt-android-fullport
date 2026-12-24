// The processor's own kernels.
#if defined(__aarch64__) || defined(_M_ARM64)
#include "../llama.cpp/ggml/src/ggml-cpu/arch/arm/repack.cpp"
#elif defined(__x86_64__) || defined(_M_X64)
#include "../llama.cpp/ggml/src/ggml-cpu/arch/x86/repack.cpp"
#endif
