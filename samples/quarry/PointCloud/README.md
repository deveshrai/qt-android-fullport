# Point Cloud Studio

A Qt Quick port of PeroxIDE's point-cloud sample: turn a 3D scan's points into a mesh
you can 3D print.

- **Opens** PLY (text and binary, with colours), XYZ / TXT / CSV / PTS / ASC, PCD (text
  and binary), LAS (uncompressed, with colours) and OBJ points. Or makes a sample scan: a
  glazed vase, LiDAR terrain with trees, a torus knot, a pebble, each with a scanner's noise
  and stray points.
- **Shows** the points as balls whose size you set (in multiples of the cloud's typical
  spacing), coloured by their own colours, height, normal or one colour; the mesh in the
  scan's colours; or both. The 3D view is drawn by the GPU (`sceneview.cpp`, a
  QQuickRhiItem: Metal, Vulkan, Direct3D or OpenGL ES), each point one instanced square
  shaded as a sphere. Drag to turn, right-drag, Shift-drag or two fingers to slide, scroll
  or pinch to zoom, double-click (or Fit) to see it all; Top, Front, Side, 3D.
- **Cleans**: thins to one point per cube of a set size; drops stray points (those whose
  neighbours are further away than usual by more than so many deviations). Undo puts the
  loaded points back.
- **Meshes** (`process.cpp`):
  - *Closed surface*: normals from each point's neighbours (PCA), turned to agree along a
    spanning tree; a signed distance to the points' tangent planes on a grid near the points;
    its zero surface by surface nets; specks dropped, pinches and small holes mended, so it
    comes out watertight. Only the grid near the points is kept, so the finest detail fits
    in a phone's memory.
  - *Terrain*: the median height over each cell of a grid (stray points don't pull it about),
    small holes filled.
  - Then Taubin smoothing (smooths without shrinking), and the scan's colours on the mesh.
- **Measures**: points, size, spacing; triangles, vertices, watertight or not, surface area
  and volume.
- **Saves** the mesh as STL, OBJ or PLY (with colours), or the cleaned points as PLY.

The meshes match the original's to the triangle (the vase: 134,984 triangles, 5.66 units²,
0.0919 units³). The vase meshes in about 0.6 s on a Mac and 1 s on a Galaxy Z Fold. The
heavy work runs on another thread, on every core, with its progress showing.

On a phone the view sits on top and the steps (Scan, Clean, Mesh, Details) are tabs below
it; wider, the steps go in a sidebar, and wider still the readouts get their own column.

    --sample 0–3 | --file PATH    start with a scan     --mesh   and mesh it
    --color 0–3   --look 0–4 (fit, top, front, side, 3D)

There is a Qt Widgets version of the same app: [PointCloudWidgets](../PointCloudWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
