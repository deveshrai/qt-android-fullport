// Finds the subject of a picture: U²-Net-p (rembg's u2netp.onnx, 4.6 MB), a small
// salient-object network, run on the CPU with ggml, the tensor library of llama.cpp.
// The model's ONNX file is read here (a small protobuf reader: the weights and the graph's
// nodes), and its graph rebuilt with ggml operations: convolutions, max-pooling, bilinear
// resizing, concatenation, ReLU, sigmoid. No ONNX runtime needed.
#pragma once

#include <QImage>
#include <QString>

#include <memory>

class Segmenter
{
public:
    Segmenter();
    ~Segmenter();
    bool load(const QString &onnxFile, QString *error);
    bool isLoaded() const;
    // How likely each pixel is to be the subject, 0–255, at the picture's size.
    QImage mask(const QImage &picture, QString *error) const;

    static constexpr int Side = 320; // the model's input

private:
    struct Net;
    std::unique_ptr<Net> m_net;
};
