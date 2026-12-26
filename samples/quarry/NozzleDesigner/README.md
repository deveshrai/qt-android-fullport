# Nozzle Designer

A Qt Quick port of PeroxIDE's nozzle-designer sample: design a rocket engine's nozzle
from its propellant, chamber pressure, size and expansion, see it in 2D, in 3D and as a
flow, and export it for CAD or a 3D printer.

- **Propellants**: LOX / RP-1, LOX / LH2, LOX / methane, N2O / HTPB and 90% H2O2.
- **Chamber**: pressure, contraction ratio and characteristic length L*.
- **Size**: by the thrust wanted at the design altitude, or by the throat's diameter.
- **Expansion**: the best ratio for a design altitude, or a ratio of your own.
- **Contour**: a Rao 80% bell or a 15° cone, with the usual throat arcs.
- **Performance**: thrust and Isp at the design altitude, at sea level and in vacuum; CF,
  c*, propellant flow, exhaust velocity, exit Mach, pressure and temperature. A nozzle
  whose flow would separate at sea level says so.
- **Structure**: six materials; the wall's thickness from the hoop stress with a safety
  factor, and the mass. **Clusters** of up to nine engines.
- **Views**: the profile to scale (QQuickPaintedItem); the nozzle or cluster in 3D, drawn
  by the GPU (the same QQuickRhiItem view as Point Cloud Studio); the flow, coloured by
  Mach number, with Mach, p/pc and T/Tc along the nozzle.
- **Export**: STL (binary, watertight), STEP (AP214, in millimetres: a solid with
  true curved surfaces for each engine) and the contour with its flow as CSV.

At sea level the numbers match the original's to the last digit shown (50.0 kN, Isp 291.0 s,
CF 1.588, throat 75.7 mm…); above 20 km the air's pressure is more exact here. Ideal-rocket theory: isentropic, one-dimensional flow of a calorically
perfect gas frozen at the chamber's composition; real engines come in a few percent lower.

On a phone the view sits on top with Profile / 3D / Flow above it, and Design, Results and
Export are tabs below; wider, the inputs go in a sidebar, and wider still the results get
their own column.

    --view 0|1|2   --cluster N   --altitude KM   --export DIR (writes STL, STEP, CSV; quits)

The app on its own, for Mac and Android:
[Rocket Nozzle Designer](https://github.com/deveshrai/Rocket-Nozzle-Designer-v1).

There is a Qt Widgets version of the same app: [NozzleDesignerWidgets](../NozzleDesignerWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
