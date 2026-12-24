# ggml, the tensor library of llama.cpp (MIT), for qmake: its CPU backend only, as
# CMakeLists.txt builds it. The few files in qmake/ stand in for those whose names clash.
GGML = $$PWD/llama.cpp/ggml

INCLUDEPATH += $$GGML/include $$GGML/src $$GGML/src/ggml-cpu $$PWD/qmake
DEFINES += GGML_USE_CPU GGML_USE_CPU_REPACK GGML_SCHED_MAX_COPIES=4
!win32: DEFINES += _XOPEN_SOURCE=600
linux: DEFINES += _GNU_SOURCE
macx {
    DEFINES += _DARWIN_C_SOURCE GGML_USE_ACCELERATE ACCELERATE_NEW_LAPACK ACCELERATE_LAPACK_ILP64
    LIBS += -framework Accelerate
}
# Always optimized: unoptimized, it takes many times as long.
QMAKE_CFLAGS_DEBUG += -O3
QMAKE_CXXFLAGS_DEBUG += -O3
QMAKE_CFLAGS_WARN_ON =
!msvc: QMAKE_CXXFLAGS_WARN_ON += -Wno-unused-function -Wno-unused-parameter -Wno-deprecated-declarations

SOURCES += \
    $$GGML/src/ggml.c \
    $$GGML/src/ggml-alloc.c \
    $$GGML/src/ggml-quants.c \
    $$GGML/src/ggml-backend.cpp \
    $$GGML/src/ggml-backend-meta.cpp \
    $$GGML/src/ggml-backend-dl.cpp \
    $$GGML/src/ggml-backend-reg.cpp \
    $$GGML/src/ggml-opt.cpp \
    $$GGML/src/ggml-threading.cpp \
    $$GGML/src/gguf.cpp \
    $$GGML/src/ggml-cpu/ggml-cpu.c \
    $$GGML/src/ggml-cpu/quants.c \
    $$GGML/src/ggml-cpu/repack.cpp \
    $$GGML/src/ggml-cpu/hbm.cpp \
    $$GGML/src/ggml-cpu/traits.cpp \
    $$GGML/src/ggml-cpu/amx/amx.cpp \
    $$GGML/src/ggml-cpu/amx/mmq.cpp \
    $$GGML/src/ggml-cpu/tiled/tiled.cpp \
    $$GGML/src/ggml-cpu/tiled/tiled-kernel.cpp \
    $$GGML/src/ggml-cpu/binary-ops.cpp \
    $$GGML/src/ggml-cpu/unary-ops.cpp \
    $$GGML/src/ggml-cpu/vec.cpp \
    $$GGML/src/ggml-cpu/ops.cpp \
    $$PWD/qmake/ggml-cxx.cpp \
    $$PWD/qmake/ggml-cpu-cxx.cpp \
    $$PWD/qmake/ggml-arch-quants.c \
    $$PWD/qmake/ggml-arch-repack.cpp
