# llama.cpp (MIT) for qmake: the library alone, as its CMakeLists.txt builds it. The model
# builders (one file each) compile together, sixteen at a time.
include(ggml.pri)
LLAMA = $$PWD/llama.cpp
INCLUDEPATH += $$LLAMA/include $$LLAMA/src
SOURCES += $$files($$LLAMA/src/*.cpp) $$files($$PWD/qmake/llama-models-*.cpp)
