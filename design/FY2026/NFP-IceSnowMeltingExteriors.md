ICE AND SNOW MELTING ON BUILDING EXTERIORS
=========================================

**Paul Caicedo**

- Original Date: November 9, 2026

## Justification for New Feature

Buildings may use hydronic tubing embedded in exterior pavement, sidewalks, parking areas, ramps, and bridge decks to melt snow and ice. EnergyPlus can model hydronic heat exchangers and provides weather data, but its existing `GroundHeatExchanger:Surface` model does not account for the mass of accumulated snow and ice or the latent energy required to melt it. As a result, simulations cannot represent this load on the plant loop or estimate snow-melting energy use.

This proposal adds a snow- and ice-melting capability to the existing plant-connected surface heat exchanger. It addresses [EnergyPlus issue 6628](https://github.com/NatLabRockies/EnergyPlus/issues/6628), which requests exterior surfaces with horizontal or sloped geometry, shading, and plant-loop integration.

## E-mail and Conference Call Conclusions

No email exchanges or conference-call conclusions are documented in the issue or repository materials reviewed for this proposal. Issue #6628 has a comment pointing to the 2023 ASHRAE Handbook chapter on snow melting and freeze protection and to a 2007 practitioner discussion; these are cited below. This section should be updated if the proposal is discussed by email or at a technicalities call. Development-team review and acceptance are pending.

## Overview

Extend `GroundHeatExchanger:Surface` to estimate snow and ice on its exposed face, account for latent heat during melting, and use optional detailed shading geometry for panel orientation and incident solar radiation. Retain the component's existing plant-loop connection and embedded-tube construction model. The intended first increment is a weather-driven, low-input estimate that fits the existing component, not a full transient snowpack or pavement-design model.

The model estimates new snow from positive changes in weather-file snow depth and liquid precipitation as ice when rain occurs below 0 C. The proposed assumptions are a fresh-snow density of 100 kg/m3 and a latent heat of fusion of 335,000 J/kg. Snow and ice remain at the melting point while available surface energy is used for melting. Mass is depleted by calculated melt energy, rather than by decreases in weather-file snow depth.

The existing implementation does not represent snowpack sensible heating, insulation, compaction, drifting, meltwater runoff, refreezing, or explicit preheat/postheat control. A user-specified Snow and Ice Retention Fraction allows naturally shedding pitched surfaces to retain only a fraction of weather-derived accumulation, with a default of 1.0. This is not an automatic pitch calculation; detailed geometry affects solar exposure only. The model also does not determine a snow-free target or system operating schedule. These limitations matter because snow-melting energy depends on control strategy, snowfall and weather, pavement thermal mass, and the desired surface condition. This proposal asks the development team to review whether that deliberately simplified first increment is suitable for EnergyPlus, or whether additional physics or controls are required before acceptance.

## Approach

Add per-panel snow/ice mass state to the existing surface heat exchanger. On the first timestep, initialize mass from current snow depth. On later timesteps, accumulate positive changes in snow depth as fresh snow and accumulate liquid precipitation as ice when rain occurs below freezing. Do not remove mass directly when weather-file snow depth decreases. This is a practical approximation for EPW inputs, not a snow-transport model: a weather-file snow-depth change is treated as new accumulation and is not corrected for site exposure, slope, compaction, or wind.

Let \(m''\) denote snow and ice mass per unit surface area in kg/m2, \(d_s\) denote weather-file snow depth in m, \(f_s\) denote the Snow and Ice Retention Fraction, \(\rho_s=100\) kg/m3 denote the fresh-snow density, \(\rho_w=1000\) kg/m3 denote liquid-water density, \(p_l\) denote liquid precipitation depth in m, \(L_f=335,000\) J/kg denote the latent heat of fusion, \(\Delta t\) denote the zone timestep in seconds, and \(q_{net,0}\) denote net heat flux toward the exposed surface at 0 C in W/m2.

For an initial timestep or a newly initialized panel:

\[
m''_n = f_s \left(\rho_s d_s + \rho_w p_l I(T_{dry}<0,\; rain)\right)
\]

After initialization, positive snow-depth changes add snow and freezing precipitation adds ice:

\[
\Delta m''_s = f_s \rho_s \max(0,d_s-d_{s,prev})
\]

\[
\Delta m''_i = f_s \rho_w p_l I(T_{dry}<0,\; rain)
\]

\[
m'' = m'' + \Delta m''_s + \Delta m''_i
\]

The exterior heat balance used by the existing top-surface routine is:

\[
q_{net,0}=q_{source}+h_cT_{wet/dry}+h_rT_{sky}+ \alpha_{solar}I_{solar}
\]

where \(q_{source}\) is the top-surface source term from the construction/source-transfer function, \(h_c\) is the exterior convection coefficient, \(h_r\) is the long-wave radiation coefficient, \(T_{sky}\) is sky temperature, \(\alpha_{solar}\) is top-surface solar absorptance, and \(I_{solar}\) is incident short-wave radiation.

The melt heat flux is capped by the available mass:

\[
q_m=\begin{cases}
0,&m''\leq0\;\text{or}\;\Delta t\leq0\;\text{or}\;q_{net,0}\leq0\\
\min(q_{net,0},m''L_f/\Delta t),&\text{otherwise}
\end{cases}
\]

\[
\Delta m''_{melt}= \min(m'',q_m\Delta t/L_f)
\]

\[
m''_{next}=m''-\Delta m''_{melt}
\]

The melt heat is removed from the top-surface balance, and the surface temperature is calculated by:

\[
T_{surf,0}=(q_{net,0}-q_m)/(h_c+h_r)
\]

In the implementation, this equation is applied iteratively with the existing construction/source coefficients. When \(m''>0\) and \(q_m>0\), the balance is not allowed to exceed the freezing/melting state represented by the capped result.

Integration pseudocode:

```text
at the first HVAC iteration of each zone timestep:
    previousSnowIceMassPerArea = snowIceMassPerArea
    accumulatedMassPerArea = calculateAccumulation(
        currentWeatherSnowDepth,
        previousWeatherSnowDepth,
        currentLiquidPrecipitationDepth,
        rainFlag,
        dryBulbTemperature,
        retentionFraction)
    snowIceMassPerArea += accumulatedMassPerArea
    previousWeatherSnowDepth = currentWeatherSnowDepth

for current/past surface heat-balance iterations:
    netFluxAtFreezing = existingTopSourceFlux
                        + convectionTerm
                        + radiationTerm
                        + absorbedIncidentSolar
    meltFlux = min(netFluxAtFreezing,
                   snowIceMassPerArea * latentHeat / timestepSeconds)
    surfaceTemperature = (netFluxAtFreezing - meltFlux)
                         / (convectionCoefficient + radiationCoefficient)

after the surface/plant iteration converges:
    meltedMassPerArea = min(snowIceMassPerArea,
                            meltFlux * timestepSeconds / latentHeat)
    snowIceMassPerArea -= meltedMassPerArea
    snowIceMass = snowIceMassPerArea * surfaceArea
    snowIceMeltRate = snowIceMassPerArea * surfaceArea / timestepSeconds
    snowIceMeltEnergy = meltedMassPerArea * surfaceArea * latentHeat
```

The relevant C++ entry points are `SurfaceGroundHeatExchangerData::UpdateSnowIceAccumulation`, `CalcTopSurfTemp`, `UpdateSnowIceMelt`, `estimateSnowIceAccumulation`, and `calculateSnowIceMeltFlux`. Accumulation is invoked once at the start of the first-zone-timestep pass; melt is calculated during existing top-surface heat-balance iterations and then applied to state/output variables after convergence. The source heat flux remains coupled to the existing plant/ConstructionProperty:InternalHeatSource solver.

At each timestep, calculate the exterior surface energy balance with the existing hydronic heat transfer, outdoor convection and long-wave exchange, and absorbed short-wave solar radiation. When there is snow or ice and net energy is available, hold the exposed surface at 0 C and apply the remaining energy to fusion, limited by the available mass and timestep duration. Reduce the stored mass by the melt amount, and report the remaining mass, melt rate, melt heat-transfer rate, and melt energy.

An optional `Shading:Site:Detailed` reference supplies exterior surface geometry. Use EnergyPlus's incident short-wave solar calculation for that geometry, including its orientation and shading. When no geometry is specified, preserve the existing unshaded horizontal solar calculation. The referenced geometry should have an area consistent with the panel length and width. The optional Snow and Ice Retention Fraction, defaulting to 1.0, scales weather-derived snow and freezing-rain accumulation to represent natural shedding on pitched surfaces.

The primary alternative considered is a new, dedicated snow-melting component. Extending `GroundHeatExchanger:Surface` is preferred because it already models embedded hydronic tubing, interacts with the plant loop, and supports ground-coupled or exposed lower surfaces. Reusing the weather file avoids requiring duplicate user schedules or new weather objects. The tradeoff is that the simplified mass estimate and surface balance do not reproduce the detailed transient pavement/snow models in the literature.

To preserve future roof and photovoltaic use, snow/ice accumulation and melt state should be separated from plant-specific component data behind small surface-level helpers. A future roof or photovoltaic surface can supply the same inputs—weather snow depth, liquid precipitation depth, dry-bulb temperature, rain state, retention fraction, incident solar, and timestep—and can then apply the returned melt flux to that surface's heat balance. It should not need to reuse the hydronic tube, construction source, or plant-loop portions of `GroundHeatExchanger:Surface`. This proposal intentionally keeps the first implementation coupled to the existing panel object while defining data and equations that are reusable across surface types.

## Precipitation and Snow Data Sources

The initial implementation reads the EPW environment variables for snow depth and liquid precipitation already maintained by `WeatherManager`:

- **Snow depth** comes from EPW field 21. Missing or nonpositive values are handled as zero for this model.
- **Liquid precipitation depth** comes from EPW field 20. It is stored as m and also used to set rain indicators and Environment output variables.
- **Rain state** comes from the EPW present-weather indicators or the existing rain threshold logic. In this implementation, freezing rain/precipitation is defined as a positive liquid precipitation depth together with outdoor dry-bulb temperature below 0 C.

EPW files are the required runtime input for this model. They may originate from TMY, TMY2, TMY3, IWEC, custom observations, or other conversion sources. TMY2 and TMY3 are different weather datasets/formats and should not be treated as inherently reliable or unreliable for this feature. Reliability depends on the source station, the completeness of the EPW fields, and whether liquid precipitation and snow depth are observed, synthesized, estimated from present-weather codes, or missing. TMY2 records can include present-weather rainfall observations that can be carried into EPW conversion, and TMY3 records can also contain precipitation fields, but both require field-level validation for the selected location. This proposal does not assume that every EPW has reliable hourly liquid precipitation. It will document missing-data behavior and should warn or fall back predictably when precipitation depth is absent.

### Recommended Weather-Data Selection

The recommended source is determined by the purpose of the simulation:

1. **Freezing-rain or measured snow-melt analysis:** use a verified actual-year EPW generated from NOAA Integrated Surface Database (ISD) observations or from an approved on-site measurement record. The EPW must contain numeric, hourly snow depth and liquid precipitation depth, and it must preserve or document the source and units of those fields.
2. **Typical-year energy screening:** for U.S. locations, prefer TMY2 over TMY3 when the selected station has both usable snow-depth and liquid-precipitation fields. A repository comparison of 10 matched TMY2/TMY3 station pairs found positive snow-depth hours in TMY2 and none in the corresponding TMY3 files; TMY2 also had positive liquid-precipitation records at some stations, while TMY3 omitted or marked precipitation as missing at many hours. TMY3 is not the preferred source for this feature unless a station-specific audit shows it has better snow and liquid coverage, or TMY2 is unavailable.
3. **Missing or uncertain precipitation fields:** do not claim freezing-rain accumulation. Use snow-depth accumulation only, or provide a user-defined precipitation schedule/input with an explicitly documented assumption.

EPW is the runtime format required by EnergyPlus; TMY2 and TMY3 are source datasets that are converted or represented as EPW. TMY2 and TMY3 do not establish data quality by themselves. A repository comparison of 10 WMO-matched TMY2/TMY3 pairs found positive snow-depth observations in TMY2 files but no positive snow-depth observations in the corresponding TMY3 files. TMY2 liquid-precipitation coverage was also available and positive at several cold-climate and wet-climate stations, whereas TMY3 retained an explicit liquid-precipitation field but frequently marked it missing. TMY2 is therefore the stronger default for U.S. typical-year snow-melting screening, provided the selected station passes a complete-field and value-range audit. TMY3 should be used only if it demonstrably provides more complete snow and liquid fields for that station. An audited actual-year EPW or NOAA ISD-derived EPW remains the strongest source for freezing-rain and measured snow-melt analysis.

The implementation should validate both fields, report missing values, and avoid applying the existing 2 mm/hour rain fallback as if it were measured freezing-rain depth.

In the existing EnergyPlus weather manager, rain can trigger a default liquid precipitation depth of 2.0 mm/hour if the rain flag is true but EPW liquid precipitation depth is zero. This default is suitable as an existing rain-indicator fallback, but it should not be represented as a measured freezing-rain value. Before this proposal is accepted, the team should decide whether freezing-rain accumulation should use the parsed liquid precipitation depth, the 2 mm/hour rain fallback, or require a verified positive precipitation field. A conservative implementation should expose and document that distinction rather than silently claiming measured freezing rain.

If a weather file lacks reliable liquid precipitation or snow-depth data, the model can still update snow depth only. Freezing-rain accumulation should be disabled unless a positive liquid precipitation depth is available and the rain/freezing condition is confirmed. Site:Precipitation schedules are not the proposed source of freezing-rain depth in this first implementation; they are design/weather-shifting mechanisms and would require a separate, explicit integration decision.

## Testing/Validation/Data Sources

Unit tests should verify snow-depth accumulation, freezing-rain accumulation, no accumulation from decreasing snow depth, the 0 C melt behavior, melt limitation by available mass, and use of incident solar radiation from detailed shading geometry. A plant-loop simulation should verify that melt energy is coupled to the existing hydronic heat transfer and that reported melt quantities have the correct area and timestep scaling. The prototype implementation in the associated pull request has focused unit tests for those calculation paths. It has not been validated against measured pavement data or the published experimental model, and a plant-loop integration test remains a validation item for review.

Validation should begin with hand-checkable mass and energy balances: snow mass from depth change and assumed density, freezing-rain mass from liquid precipitation, and melt mass from energy divided by latent heat of fusion. Exercise both the optional-geometry and no-geometry cases. Before acceptance, the development team should decide whether a comparison against published or measured pavement data is required and define the corresponding validation case and acceptance criteria.

Validation data sets must identify whether liquid precipitation is observed, synthesized from present-weather codes, or missing. At minimum, unit tests should cover positive and missing snow depth, positive and missing liquid precipitation, rain below 0 C, rain at or above 0 C, and the 2 mm/hour fallback's effect on freezing-rain accumulation. A plant-loop test should use a weather file with known snow and precipitation fields and report the assumptions used.

## Input Output Reference Documentation

Update the `GroundHeatExchanger:Surface` description to document the weather-derived accumulation assumptions, melt energy balance, and optional geometry. Describe the new `Shading Surface Name` input, provide an IDF example, and document the new snow/ice mass and melt output variables.

## Input Description

The existing `GroundHeatExchanger:Surface` fields remain unchanged. Add two optional fields:

- **Snow and Ice Retention Fraction**: fraction of weather-derived snow depth increases and freezing precipitation retained on the surface, from 0.0 to 1.0, default 1.0.
- **Shading Surface Name**: name of a `Shading:Site:Detailed` surface whose orientation and incident solar radiation represent the active panel. If omitted, use the existing unshaded horizontal solar calculation.

Snow depth and liquid precipitation are taken from the weather data. No additional accumulation schedule or user-specified snow-density field is proposed.

## Outputs Description

Add the following outputs for each surface heat exchanger:

- **Ground Heat Exchanger Snow and Ice Mass** (kg): estimated remaining accumulated mass on the panel.
- **Ground Heat Exchanger Snow and Ice Melt Rate** (kg/s): melt rate during the timestep.
- **Ground Heat Exchanger Snow and Ice Melt Heat Transfer Rate** (W): latent heat rate used for melting.
- **Ground Heat Exchanger Snow and Ice Melt Energy** (J): latent heat used for melting during the timestep.

Existing plant-side and surface heat-transfer outputs continue to report the component's hydronic operation.

## Engineering Reference

Snow-melting design loads and system operation are covered in ASHRAE Handbook—HVAC Applications, Chapter 52, “Snow Melting and Freeze Protection” (2023 edition). Published transient models provide a more detailed basis for pavement heat transfer and experimental comparison than the simplified weather-driven mass estimate proposed here. This model is not intended to replace detailed site-specific snow or pavement design calculations.

## Example File and Transition Changes

No new top-level object is proposed, and no input transition is required because the new geometry reference is optional. The Input Output Reference example shows a `GroundHeatExchanger:Surface` connected to a plant loop and a matching `Shading:Site:Detailed` surface for panel geometry.

## References

- [EnergyPlus issue 6628: Add capability to model Ice and Snow Melting on Building Exteriors](https://github.com/NatLabRockies/EnergyPlus/issues/6628)
- ASHRAE. 2023. *ASHRAE Handbook—HVAC Applications*, Chapter 52, “Snow Melting and Freeze Protection.” The chapter was cited in the issue discussion; consult the Handbook for its detailed design guidance.
- Liu, X., S. J. Rees, and J. D. Spitler. 2007. “Modeling Snow Melting on Heated Pavement Surfaces. Part I: Model Development.” *Applied Thermal Engineering* 27(5–6):1115–1124. [https://doi.org/10.1016/j.applthermaleng.2006.06.017](https://doi.org/10.1016/j.applthermaleng.2006.06.017).
- Liu, X., S. J. Rees, and J. D. Spitler. 2007. “Modeling Snow Melting on Heated Pavement Surfaces. Part II: Experimental Validation.” *Applied Thermal Engineering* 27(5–6):1125–1131. [https://doi.org/10.1016/j.applthermaleng.2006.07.029](https://doi.org/10.1016/j.applthermaleng.2006.07.029).
- Ramsey, J. W., et al. 1999. *Updated Design Guidelines for Snow Melting Systems*. ASHRAE Research Project 926-RP, as cited in the archived BLDG-SIM discussion and Liu et al. (2007).
- Rees, S. J., et al. 2001. *Development of a Two-Dimensional Transient Model of Snow-Melting System, and Use of the Model for Analysis of Design Alternatives*. ASHRAE Research Project 1090-RP, as cited in the archived BLDG-SIM discussion.
- Liu, X. 2007. “[BLDG-SIM] How to model Snowmelt System in eQUEST?” Archived practitioner discussion, October 26. [https://onebuilding.org/archive/bldg-sim-onebuilding.org/2007-October/034952.html](https://onebuilding.org/archive/bldg-sim-onebuilding.org/2007-October/034952.html).
- National Renewable Energy Laboratory and EnergyPlus weather archives. TMY2 weather data are publicly downloadable. Example: [Chicago O'Hare TMY2 EPW archive](https://energyplus-weather.s3.amazonaws.com/north_and_central_america_wmo_region_4/USA/IL/USA_IL_Chicago-OHare.725300_TMY2/USA_IL_Chicago-OHare.725300_TMY2.zip).
- NREL TMY3 documentation describes the 1991-2005 typical-meteorological-year source period and EPW-compatible station data. TMY3 should be evaluated at the same station and field level rather than assumed to contain reliable precipitation.
- National Centers for Environmental Information. *Integrated Surface Database*. Public source observations include snow depth and precipitation elements. [https://www.ncei.noaa.gov/products/land-based-station/integrated-surface-database](https://www.ncei.noaa.gov/products/land-based-station/integrated-surface-database). The raw global hourly data are also available at [NCEI global hourly weather data](https://www.ncei.noaa.gov/data/global-hourly/) and the [public AWS data bucket](https://noaa-global-hourly-pds.s3.amazonaws.com/index.html).
- EnergyPlus Input Output Reference, `GroundHeatExchanger:Surface` and `Shading:Site:Detailed`.
