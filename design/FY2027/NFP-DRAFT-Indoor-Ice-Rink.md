INDOOR ICE RINK MODEL
======================

**DRAFT proposal; Author: Paul Caicedo; Organization: not specified**

 - DRAFT - December 21, 2026
 - Tracked by issue #12015
 - EnergyPlus V27.1 target on the `develop` branch

## Justification for New Feature ##

EnergyPlus has no native plant-component model for an indoor ice rink. Modelers currently approximate rink cooling with other plant and surface systems, without a self-contained representation of rink availability, floor-surface heat transfer, brine-to-slab cooling, and optional resurfacing loads.

This proposal defines a native `IceRink:Indoor` component for indoor rink demand-side simulation. The feature is needed to support ice-arena building, plant, and zone heat-balance modeling with explicit rink-specific inputs and clear limits. It does not imply that the implementation has been approved or that a universal rink calibration is known.

This is a newly written draft proposal. No indoor ice-rink NFP was present in the old PR #8436 or elsewhere in the repository and issue history reviewed for this request.

## E-mail and Conference Call Conclusions ##

**DRAFT - no conference call conclusions are available yet.** No development-team conference call or email discussion has been recorded for this proposal. According to `doc/module-developer/src/modules-in-energyplus/adding-new-features.tex`, development-team discussion and approval should precede adding a new feature. That sequence was missed for this proposal: implementation work and PR #12016 began before the NFP process was completed. Development-team discussion and approval are still required, and the implementation should not be considered process-compliant or approved until that review is complete.

Appendix G intellectual-property disclosure has not been completed for this draft. It must be filled out and submitted to the proper people before approval or contribution rights can be considered established.

## Overview ##

`IceRink:Indoor` represents an indoor rink as a demand-side component on a chilled-water plant loop. The component uses a selected floor surface in the zone heat balance and supplies the rink heat flux to that surface. Availability and ice-surface temperature are controlled with schedules. An optional resurfacing schedule adds a time-averaged load for applying and freezing resurfacing water.

The proposal is intentionally limited to a steady, homogeneous ice-layer model coupled to a lumped brine-to-slab heat exchanger. It does not provide a transient slab, embedded-pipe circuit, spatial ice-temperature, or detailed resurfacer spreading model.

## Approach ##

### Plant integration

Add `IceRink:Indoor` to the plant equipment data and dispatch tables as a demand-side, plant-loop component. The component will:

- scan the plant loop for its named inlet and outlet nodes;
- register and initialize component flow;
- request a mass flow rate for the current cooling load;
- set the outlet temperature from the sensible heat removed;
- report positive cooling rate and load variables through the plant framework.

### Zone surface heat balance

The component applies a signed surface heat flux to the selected floor surface. The sign convention follows existing radiant HVAC surface loading: positive flux is heat added to the surface. Rink cooling removes heat from the surface and resurfacing adds heat.

### Ice-layer and heat-exchanger calculation

The steady ice-layer conduction rate is:

\[
Q_{\mathrm{ice}\rightarrow\mathrm{floor}}
= \frac{k_{\mathrm{ice}}A}{\delta_{\mathrm{ice}}}
(T_{\mathrm{ice}}-T_{\mathrm{floor}})
\]

where `k_ice` is user-specified ice thermal conductivity, `A` is the floor surface area, `delta_ice` is user-specified ice thickness, `T_ice` is the setpoint schedule value, and `T_floor` is the current inside-face temperature.

The brine-to-slab exchanger is represented by a required, user-calibrated effectiveness:

\[
Q_{\mathrm{available}}
= \epsilon \dot m c_p \max(T_{\mathrm{floor}}-T_{\mathrm{in}},0)
\]

The component limits cooling to the lesser of requested cooling and available heat extraction. No universal effectiveness default is proposed.

### Resurfacing

For resurfacing, the proposed event energy per unit water mass is:

\[
E_{\mathrm{resurface}}
= m_w[c_{p,w}T_w+h_f-c_{p,i}T_{\mathrm{ice}}]
\]

The time-averaged heat rate is the event energy multiplied by the resurfacing schedule fraction and divided by the event duration. The schedule fraction is an activity fraction, not an event count.

## Testing/Validation/Data Sources ##

Draft implementation validation is based on:

- focused unit tests for physical-input edge cases, ice conduction direction and magnitude, and resurfacing event scaling;
- an example `IceRink:Indoor` plant-loop IDF for cross-platform smoke validation;
- successful CMake unit-test and runnable-example checks as reported on PR #12016.

No measured rink dataset or calibration source is proposed as a universal default. Rink-specific ice conductivity, thickness, brine-to-slab effectiveness, resurfacing mass, water temperature, duration, and controls require source data or calibration for the modeled facility. Publication of only one rink's calibration would not establish portable assumptions.

Before approval, development-team reviewers should determine whether additional empirical or benchmark validation is needed.

## Input Output Reference Documentation ##

Document the `IceRink:Indoor` object in the Input Output Reference. Document:

- the demand-side plant-loop node requirements;
- floor-surface selection;
- availability and setpoint schedule semantics;
- required effectiveness calibration;
- optional resurfacing schedule and parameters;
- limits and assumptions;
- no universal or illustrative calibration defaults.

## Input Description ##

The proposed `IceRink:Indoor` object is:

```idf
IceRink:Indoor,
  \field Name
  \field Availability Schedule Name
  \field Rink Surface Name
  \field Chilled Water Inlet Node Name
  \field Chilled Water Outlet Node Name
  \field Ice Surface Temperature Setpoint Schedule Name
  \field Design Water Flow Rate
  \field Ice Thickness
  \field Ice Thermal Conductivity
  \field Calibrated Brine-to-Slab Heat Exchanger Effectiveness
  \field Resurfacing Schedule Name
  \field Resurfacing Water Mass per Event
  \field Resurfacing Water Temperature
  \field Resurfacing Event Duration;
```

Required fields include name, schedules, floor surface, inlet/outlet nodes, design flow, ice thickness, ice conductivity, and effectiveness. Resurfacing fields are optional as a group. The availability schedule is a fraction from zero to one. The setpoint schedule is in degrees Celsius and must remain below freezing. Resurfacing schedule values are fractions from zero to one.

## Outputs Description ##

Proposed output variables:

- `Ice Rink Cooling Rate`
- `Ice Rink Cooling Energy`
- `Ice Rink Plant Mass Flow Rate`
- `Ice Rink Floor Inside Surface Temperature`
- `Ice Rink Plant Inlet Temperature`
- `Ice Rink Plant Outlet Temperature`
- `Ice Rink Resurfacing Heat Rate`

No proposed meter changes or EMS mappings are included. Existing tabular or SQL output infrastructure should be used in the standard manner.

## Engineering Reference ##

The Engineering Reference section will explain steady one-dimensional ice conduction, the lumped heat-exchanger effectiveness, plant outlet-temperature calculation, and the resurfacing sensible-plus-latent energy balance. It will explicitly state that the model does not resolve slab thermal storage, embedded-pipe geometry or circuit variation, spatial ice-temperature gradients, ice-mass transients, surface drainage, or nonuniform resurfacer freeze times.

The model basis should remain consistent with the existing rink implementation and published ice-rink refrigeration literature cited by the implementation. Final references and whether any additional assumptions require revision should be decided during development-team review.

## Example File and Transition Changes ##

Add `testfiles/IceRinkIndoor.idf` as a runnable demonstration with an explicit comment that its effectiveness and resurfacing inputs are illustrative rather than universal.

Update `testfiles` and unit-test registrations only as needed for V27.1. The proposal does not require a compatibility transition for existing input objects because this adds a new object. It does require an IDD change, IDD validation, documentation updates, and example validation for V27.1.

## References ##

- Issue #12015: complete and port the indoor ice rink model for EnergyPlus V27.1.
- PR #12016: draft implementation on `develop`.
- [New Feature Proposal template](https://github.com/NatLabRockies/EnergyPlus/blob/develop/design/TEMPLATE.md) (Appendix F format)
- Teyssedou, Gabriel (2007), [_Computer model of the refrigeration system of an ice rink_](https://spectrum.library.concordia.ca/id/eprint/975635/), master's thesis, Concordia University, as a historical modeling reference; final citation and technical adequacy require review.
