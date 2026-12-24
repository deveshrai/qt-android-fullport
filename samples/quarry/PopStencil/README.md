# Pop Stencil

A Qt Quick port of PeroxIDE's pop-stencil sample. Give it a picture and it finds the
subject (a person, a pet, a building, a burger), turns it into pop art, and traces it into
an SVG and a set of stencils you can cut and spray.

- **Finds the subject** with U²-Net-p (rembg's `u2netp.onnx`, 4.6 MB), a small
  salient-object network, run on the CPU with **ggml**, the tensor library of
  [llama.cpp](https://github.com/ggml-org/llama.cpp). The model isn't in the app: it's
  downloaded the first time it's needed, checked against its SHA-256 and kept in the
  cache folder. Offline, the whole picture is used. `segmenter.cpp` reads the ONNX file
  itself (a small protobuf reader) and rebuilds its graph from ggml operations:
  convolutions, max-pooling, bilinear resizing, concatenation, ReLU and sigmoid. Its masks
  match onnxruntime's (99.7% of pixels agree on subject or not). It takes about half a second
  on a Mac and about a second on a Galaxy Z Fold.
- **Pop art**: the subject's tones cut into 2 to 5 bands, each an equal share of its
  pixels, measured against their surroundings. Six palettes, and a 2 × 2 grid.
- **SVG**: the tones traced into smooth curves (`trace.cpp`: pixel outlines, simplified,
  then curves through the middle of each side, with sharp turns kept as corners). The layers
  nest the way a stencil is sprayed: the whole subject first in the lightest colour, then
  each darker part.
- **Stencils**: one SVG per layer, in spraying order, in black with registration marks.

On a phone the views are tabs along the top, the settings sit below the picture and Export
runs along the bottom. On a wider screen the settings go in a sidebar.

    --sample | --open FILE   start with a picture
    --view original|subject|pop|stencils  --palette 0–5  --tones 2–5  --grid 1  --whole 1

`POP_STENCIL_MODEL=/path/u2netp.onnx` uses a model you already have.

## Third-party

- `3rdparty/ggml`: ggml from llama.cpp v1.2.0, MIT (`3rdparty/ggml/LICENSE`). Only the core
  and the CPU backend; the GPU backends were left out.
- `sample/flower.jpg`: from Qt's composition example, BSD-3-Clause.
- The model: U²-Net (Qin et al., Apache-2.0), as published by rembg.

There is a Qt Widgets version of the same app: [PopStencilWidgets](../PopStencilWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
