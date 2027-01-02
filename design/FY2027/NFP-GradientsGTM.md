# GradientsGTM: Segmented Geothermal Gradient Extension to EnergyPlus Undisturbed Ground Temperature Models

*Koon Beng Ooi, Independent Researcher, Renewable Energies*

- Original Date: 21st November 2026
- Revision Date: 22nd November 2026

## Justification for New Feature

The existing EnergyPlus undisturbed ground-temperature models—the Kusuda-Achenbach, Xing, and FiniteDifference models—represent climatic temperature variations near the ground surface (<15 m) but assume that ground temperatures become effectively constant below the depth influenced by seasonal weather.

In reality, geothermal heat flux causes ground temperature to continue increasing with depth. This geothermal gradient is well documented and varies substantially by region (e.g., 25–30 °C/km average continental crust per IPCC, and 6–69 °C/km across USGS measurements). Neglecting geothermal gradients underestimates deep-ground temperatures encountered by Vertical Ground Heat Exchangers (VGHEs) used in Ground Source Heat Pump (GSHP) systems.

As the building sector transitions toward net-zero energy, VGHEs serve as a primary choice for high-performance GSHP systems. Unlike shallow horizontal or slinky loops installed in the top 1–2 m of soil, VGHE boreholes are drilled to depths of 50 to 150+ m. Incorporating deep-earth geothermal gradients allows building designers to accurately model farfield ground temperatures, size borehole lengths and spacing, and evaluate seasonal thermal recharge in solar-assisted GSHP (SAGSHP) systems.

`GradientsGTM` extends existing undisturbed ground-temperature calculations by allowing user-defined piecewise-linear geothermal gradients below the near-surface climatic zone, bridging the gap between surface weather-driven thermal waves and deep-earth thermodynamics.

## E-mail and Conference Call Conclusions

Proposed via [Pull Request #11886](https://github.com/NatLabRockies/EnergyPlus/pull/11886) (`NatLabRockies/EnergyPlus`). Following collaborator feedback (`@mitchute`), this New Feature Proposal is submitted under `/design/FY2027` for EnergyPlus development team review.

In parallel with this pull request, a Q1 journal manuscript is in preparation evaluating `GradientsGTM` versus the standard Kusuda-Achenbach model for a solar-assisted vertical ground heat exchanger (SAGSHP) winter heating system across Beijing, Shanghai, and Lhasa. Following Dr. Drury Crawley's suggestion, if a member of the NatLabRockies EnergyPlus team is interested in co-authoring the paper—particularly around the model architecture, numerical blending formulation, and verification—please note so in the PR review.

## Overview

`GradientsGTM` extends EnergyPlus undisturbed ground-temperature modeling through a piecewise-linear representation of geothermal gradients, enabling representation of both linear and nonlinear deep-ground temperature profiles.

The feature introduces a new extensible IDD object: `Site:GroundTemperature:Undisturbed:GradientSegments`.

The model smoothly blends the dynamic near-surface Kusuda-Achenbach temperature profile with the steady-state deep-earth segmented gradient profile using:
- A **Transition Depth** where the geothermal gradient begins.
- A **Blend Width** to smoothly interpolate between the Kusuda-Achenbach seasonal wave and the deep gradient profile without numerical discontinuities.
- A **Reference Temperature** anchoring the gradient profile at the transition depth (defaulting to 15.0 °C).
- An extensible list of **Gradient Segments**, each defined by an `Upper Depth`, `Lower Depth`, and `Gradient` (K/m).

## Approach

1. **IDD & Schema Integration:** Add `Site:GroundTemperature:Undisturbed:GradientSegments` as an extensible object in `idd/Energy+.idd.in` and register it in `idd/schema/modify_schema.py` and `idd/schema/generate_epJSON_schema.py`.
2. **Model Implementation:** Implement `GradientsGTM` (`GradientsGTM.hh` and `GradientsGTM.cc`) inheriting from `BaseGroundTempsModel`, register `GradientSegments` in `BaseGroundTemperatureModel.hh`, and instantiate it in `GroundTemperatureModelManager.cc`.
3. **VGHE Coupling & Validation:** Integrate `GradientsGTM` into `Vertical.cc` for `GroundHeatExchanger:System` undisturbed ground temperature lookups, issuing non-fatal warnings (`ShowWarningError`) if segments overlap, contain depth gaps, or mismatch the borehole depth by more than 0.5 m.
4. **Backward Compatibility:** The new object is strictly opt-in; existing IDF files without `Site:GroundTemperature:Undisturbed:GradientSegments` run unchanged.

## Testing/Validation/Data Sources

- **Unit Testing:** Added C++ unit tests in `tst/EnergyPlus/unit/GradientsGTM.unit.cc` verifying `segmentTemperatureAt()`, `blendWeight()`, reference temperature parsing, extensible field parsing (`upper_depth_1`, `lower_depth_1`, `gradient_1`), and segment gap/overlap/depth-mismatch warnings.
- **Empirical Verification (Mulgrave, Australia):** Verified against measured deep ground temperature data of 17.0 °C at 50 m depth in South East Melbourne (Ooi & Noguchi, 2017; gradient 0.057 K/m from 15–50 m with $T_{\text{ref}} = 15.0\ ^\circ\text{C}$), yielding $T(50\ \text{m}) = 16.995\ ^\circ\text{C}$ (0.005 °C absolute error).
- **Analytical & Multi-City System Validation:** Verified simulated farfield profiles against analytical linear gradient calculations (within 0.002 °C) and evaluated a 3 × 100 m VGHE solar-assisted GSHP radiant-floor heating system across three Chinese climate/geothermal zones (Zhu et al., 2015):
  - **Beijing** (0.033 K/m): +4.06% SPF improvement vs. Kusuda-Achenbach
  - **Shanghai** (0.040 K/m): +2.36% SPF improvement vs. Kusuda-Achenbach
  - **Lhasa** (0.120 K/m): +5.67% SPF improvement vs. Kusuda-Achenbach

## Input Output Reference Documentation

Add a new subsection for `Site:GroundTemperature:Undisturbed:GradientSegments` under `Site:GroundTemperature:Undisturbed` in the Input Output Reference, documenting all fields, units, default values, and segment continuity warnings.

The feature affects existing `GroundHeatExchanger:System` output variables without requiring new output variables:
- `Ground Heat Exchanger Farfield Ground Temperature`
- `Ground Heat Exchanger Average Borehole Temperature`
- `Ground Heat Exchanger Inlet Temperature`
- `Ground Heat Exchanger Heat Transfer Rate`

## Input Description

The new IDD object is defined as follows:

```idd
Site:GroundTemperature:Undisturbed:GradientSegments,
  \memo Undisturbed ground temperature model using segmented geothermal gradients.
  \extensible:3 - repeat last three fields, remembering to remove ; from "inner" fields.
  A1,  \field Name
  N1,  \field Number of Segments
  N2,  \field Transition Depth
       \units m
       \default 15.0
  N3,  \field Blend Width
       \units m
       \default 5.0
  N4,  \field Reference Temperature
       \units C
       \default 15.0
  N5,  \field Upper Depth 1
       \begin-extensible
       \units m
  N6,  \field Lower Depth 1
       \units m
  N7;  \field Gradient 1
       \units K/m

## Example File and Transition Changes ##

A new example file, `GSHPSimple-VGHEgradient.idf`, has been added to the `testfiles` directory. This file is a modification of the existing `GSHPSimple-GLHE.idf` example. It demonstrates a 3-zone residential building coupled with a Vertical Ground Heat Exchanger using a 2-segment gradient profile to illustrate the extensible fields. 

No transition rules are required because this is an entirely new object. Existing IDFs will remain unaffected unless they explicitly select this new model.