GradientsGTM Undisturbed Ground Temperature Model
=================================================

**Ooi Koon Beng, Independent Researcher**

 - Original Date: December 3, 2026
 - Revision Date: December 3, 2026


## Justification for New Feature ##

As the building sector transitions toward net-zero energy, Vertical Ground Heat Exchangers (VGHE) are becoming the premium choice for high-performance Ground Source Heat Pumps (GSHP). Unlike shallow horizontal or slinky loops that sit in the top 1-2 meters of soil, VGHE boreholes are drilled to depths of 100 to 150+ meters. However, the Earth's crust has a natural geothermal gradient (typically 0.02 to 0.04 K/m, but exceeding 0.10 K/m in active tectonic zones like Lhasa, China). Existing undisturbed ground temperature models in EnergyPlus (Kusuda, Xing, and FiniteDifference) only calculate the depth- and time-varying near-surface temperatures (<15 meters) and assume a uniform deep-earth temperature below this depth. Ignoring the deep-earth geothermal gradient leads to a systematic underestimation of GSHP efficiency. This new feature allows users to define depth-dependent, segmented gradients, providing a significantly more accurate baseline for deep VGHE simulations.

## E-mail and Conference Call Conclusions ##

N/A (Initial proposal submission)

## Overview ##

This NFP introduces a new undisturbed ground temperature model: `Site:GroundTemperature:Undisturbed:GradientSegments`. The model smoothly blends the dynamic, near-surface Kusuda-Achenbach temperature with a steady-state deep-earth geothermal gradient. While the Kusuda model is perfectly adequate for shallow slinky loops, it fails at the depths required for high-performance VGHEs. This new model bridges the gap between surface weather-driven thermal waves and deep-earth thermodynamics, catering to both linear and non-linear ground temperature profiles.

## Approach ##

The model calculates the undisturbed ground temperature at a given depth by blending the standard Kusuda temperature (for shallow depths) with a segmented linear gradient (for deep depths). It utilizes:
1. A user-defined `transition_depth` (the depth at which the gradient begins).
2. A `blend_width` to linearly interpolate between the Kusuda wave and the steady-state gradient, preventing numerical discontinuities.
3. A `reference_temperature` (typically the annual mean temperature at the transition depth).
4. An extensible array of segments, each defined by an `upper_depth`, `lower_depth`, and `gradient`.

## Testing/Validation/Data Sources ##

1. **Unit Tests:** C++ unit tests have been added to verify the `segmentTemperatureAt` and `blendWeight` calculations, ensuring correct interpolation across multiple segments.
2. **Parser Validation:** A dedicated 2-segment test IDF was created to ensure the JSON input processor correctly reads extensible fields (e.g., `upper_depth_1`, `upper_depth_2`), and the output log verifies correct gradient application.
3. **Analytical Verification:** Simulation results were compared against analytical calculations of the linear gradient, demonstrating numerical accuracy within 0.002 °C.
4. **Case Study Validation:** A 3-city study (Beijing, Shanghai, Lhasa) was conducted demonstrating SPF improvements of 2.17% to 9.10% when compared to the pure Kusuda model.

## Input Output Reference Documentation ##

The new object requires an update to the Input Output Reference to explain the blending logic, the transition depth, and the extensible segments.

## Input Description ##

A new IDD object will be added:
```idd
Site:GroundTemperature:Undisturbed:GradientSegments,
       \memo Undisturbed ground temperature model using segmented geothermal gradients.
  A1,  \field Name
  N1,  \field Number of Segments
  N2,  \field Transition Depth {m}
  N3,  \field Blend Width {m}
  N4,  \field Reference Temperature {C}
  N5,  \field Upper Depth 1 {m}
  N6,  \field Lower Depth 1 {m}
  N7,  \field Gradient 1 {K/m}