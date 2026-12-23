Indoor Ice Rink
===============

**Paul Caicedo**

 - Original Date: December 21, 2026
 - Revision Date: December 23, 2026
 - Issues [#6581](https://github.com/NatLabRockies/EnergyPlus/issues/6581) and [#12015](https://github.com/NatLabRockies/EnergyPlus/issues/12015), pull request [#12016](https://github.com/NatLabRockies/EnergyPlus/pull/12016)

## Justification for New Feature ##

EnergyPlus has no model for an ice rink.

 - **Energy use.** Canada had 2,183 arenas in 2014. They used 17.2 PJ, or 1.46 GJ/m² (406 kWh/m²) of floor area ([Statistics Canada 2016](https://www150.statcan.gc.ca/n1/daily-quotidien/160830/dq160830d-eng.htm)). In Sweden, refrigeration takes 43% of the energy of an ice rink on average ([Kaya 2017](https://www.ekanalys.se/_files/ugd/bbc3c3_d769c34f555a401698e311a5040172c7.pdf), p. 3).
 - **Codes and funding programs need these models.** A study for the BC Energy Step Code left ice rinks out because most programs are not made for their low temperatures and refrigeration systems ([Morrison Hershfield 2019](https://www2.gov.bc.ca/assets/gov/farming-natural-resources-and-industry/construction-industry/building-codes-and-standards/step-code-resources/reports-and-guides/bc-step-code-public-sector-buildings-report-rev2_1.pdf), p. 28). Canada's Green Municipal Fund asks for calibrated models that include the ice plant, and names EnergyPlus as an accepted program ([FCM 2026](https://media.fcm.ca/documents/programs/gmf/smb-green-buildings-pathway-feasibility-study-guidance-gmf), pp. 14 and 30).
 - **Other programs have a rink model**, such as DOE-2.2 ([Dictionary 2014](https://doe2.com/Download/DOE-22/DOE22Vol2-Dictionary_48r.pdf), pp. 476-481) and IDA ICE ([EQUA](https://www.equa.se/fr/ida-ice-5/extensions/ice-rinks-and-pools)).
 - **The closest EnergyPlus object is not made for ice.** `ZoneHVAC:LowTemperatureRadiant` can cool a floor, but it moves no water vapor from the zone air to a surface below the dew point, and it has no resurfacing, freezing or melting. It also calculates the heat transfer in the pipes with built-in properties of water, which stay constant below 1.85°C. In the example arena of this proposal, the pipes need a difference of 2.5 K between the brine and the slab at the mean flow rate and load. With the default option of the radiant system, this difference would be 0.1 K.

## Earlier Work ##

The request is from 2018 ([#6581](https://github.com/NatLabRockies/EnergyPlus/issues/6581)). Five pull requests came before this one, and none was merged:

| Pull request | Dates | Content |
|---|---|---|
| [#7155](https://github.com/NatLabRockies/EnergyPlus/pull/7155) | Feb. 2019 to Feb. 2020 | First code, and an NFP by Moncef Krarti and Punya Sloka Dash ([version 4](https://github.com/NatLabRockies/EnergyPlus/blob/f81af2b3992586e4f98ba3cdcaa18ba7d4e9121f/design/FY2019/NFP_icerink_V4.md)) |
| [#7536](https://github.com/NatLabRockies/EnergyPlus/pull/7536) | Oct. 2019 to Aug. 2020 | Newer code. A reviewer asked to add the final NFP, but it was not carried over. |
| [#8127](https://github.com/NatLabRockies/EnergyPlus/pull/8127) | Jul. 2020 | Newer code |
| [#8436](https://github.com/NatLabRockies/EnergyPlus/pull/8436) | Dec. 2020 to Apr. 2022 | Newer code. A reviewer asked for the NFP again. |
| [#9030](https://github.com/NatLabRockies/EnergyPlus/pull/9030) | Aug. to Sep. 2021 | Latest code, with a cleanup by the development team |

This proposal keeps the main idea of the 2019 NFP: the rink floor is a zone surface with a heat source at the depth of the pipes, calculated like the floor of a low temperature radiant system. According to that NFP, [Mun and Krarti (2011)](https://doi.org/10.1016/j.buildenv.2010.11.008) had built a floor model of this kind into EnergyPlus and validated it with a laboratory rink. The proposal adds the parts that the 2019 NFP left open: the heat exchange between the pipes and the floor with the properties of the real fluid, the equations for resurfacing, freezing, melting and water vapor, the input for the pipes and the plant loop, and checks against measurements in two arenas. The source code is new. It has the same names for the object, the file and the data structure as these pull requests. A comparison line by line found no other common lines than EnergyPlus patterns, such as function signatures and output variable calls.

The first draft of December 21 is replaced. It said that no earlier NFP existed, which was wrong, and it described a simpler model with the heat exchanger effectiveness as an input.

## E-mail and Conference Call Conclusions ##

None yet. The development team has not discussed this proposal. The pull request was opened before the proposal was approved, so its code is a prototype for the discussion. The questions from the reviews of the earlier pull requests are answered [at the end](#questions-from-the-earlier-reviews).

## Overview ##

The proposal adds one object, `IceRink:Indoor`. It connects a floor surface to the demand side of a plant loop, as `SwimmingPool:Indoor` does. Existing objects describe the rest of the arena:

| Part of the arena | Object |
|---|---|
| Ice, concrete and insulation | Construction of the floor surface, with the ice as the inside layer |
| Depth and spacing of the pipes | `ConstructionProperty:InternalHeatSource` |
| Brine or glycol | `FluidProperties:*` |
| Chillers, pumps, heat recovery | Supply side of the `PlantLoop` |
| Skaters and lights | `People`, `Lights` |
| Dehumidification | `ZoneControl:Humidistat` and the air system |
| Heating below the insulation (frost protection) | Outside boundary condition of the floor |
| Headers outside of the floor | `Pipe:Indoor` |
| Hot water for resurfacing | `WaterUse:Equipment` |

![Figure 1](NFP-Indoor_Ice_Rink-Figure01.png)

*Figure 1. Heat flows in the floor of an ice rink and how the model calculates them.*

## Approach ##

### Floor and Ice ###

EnergyPlus calculates convection, long-wave radiation, the radiation from lights and the sun, and conduction for the rink floor as for any other surface. In one time step, the conduction transfer functions with a heat source and the surface heat balance make the mean temperature at the depth of the pipes, $T_p$, and the ice surface temperature, $T_i$, linear in two heat fluxes:

```math
T_p = a_p + b_p \, q''_s + c_p \, q''_w \qquad\qquad T_i = a_i + b_i \, q''_s + c_i \, q''_w
```

The rink model calculates these two heat fluxes: $q''_s$ from the fluid at the depth of the pipes, and $q''_w$ from the water and the water vapor at the ice surface. The coefficients contain the storage of heat in all layers and the present conditions in the zone. They come from the coefficients that the low temperature radiant systems already use.

### Pipes and Fluid ###

The model uses the resistance method for thermally active slabs of Koschenz and Lehmann (2000), in the form of the [TRNSYS 16 manual](https://web.mit.edu/parmstr/Public/Documentation/06-MultizoneBuilding.pdf) (Volume 6, pp. 6-150 to 6-157), with one new term. The resistances of the fluid film, the pipe wall and the floor around the pipes, per unit of pipe length, are:

```math
R_f = \frac{1}{\pi \, k_f \, Nu} \qquad R_w = \frac{\ln(d_o/d_i)}{2 \pi \, k_w} \qquad R_x = \frac{1}{2 \pi \, k_c} \left[ \ln \frac{s}{\pi \, d_o} - \frac{\chi X}{1 + \chi X / 3} \right]
```

```math
X = \left( \frac{\pi \, d_o}{2 \, s} \right)^2 \qquad \chi = \frac{1 - \beta}{1 + \beta} \qquad \beta = 2 \pi \, k_c \, (R_f + R_w)
```

Here $d_o$ and $d_i$ are the pipe diameters, $s$ is the pipe spacing, and $k_f$, $k_w$ and $k_c$ are the conductivities of the fluid, the pipe and the floor around the pipes. The logarithm is the published term for a row of line sinks. The manual limits it to $d_o/s < 0.2$, but rinks have 25 mm pipes at 75 to 100 mm centers, which is 0.25 to 0.33. The second term is new. It extends the formula to these floors, and Figure 2 shows its effect.

![Figure 2](NFP-Indoor_Ice_Rink-Figure02.png)

*Figure 2. Heat flow into a row of pipes, with different pipe diameters, depths, and heat transfer coefficients at the ice and in the pipes. The largest error falls from 8.6% to 0.3%.*

**Derivation of the second term.** This is the first order of the multipole method ([Claesson and Hellström 2011](https://doi.org/10.1080/10789669.2011.609927)) for a row of pipes that take heat from one side. With $z = x + iy$ from the center of a pipe and $y$ toward the ice, the temperature around the pipes is the sum of line sinks with the strength $q'$, the uniform gradient that brings all of the heat from the ice side, and a dipole at each pipe:

```math
T = T_0 + \frac{q'}{2 \pi k_c} \, \mathrm{Re} \, \ln \left( 2 \sin \frac{\pi z}{s} \right) + \frac{q' y}{2 k_c s} + D \, \frac{\pi}{s} \, \mathrm{Re} \left( i \cot \frac{\pi z}{s} \right)
```

At the outside of the pipe, $r = d_o/2$, the film and the pipe wall require $T - T_f = \beta r (\partial T / \partial r)$, where $T_f$ is the fluid temperature. The mean around the pipe gives $T_0$, and with it the logarithm in $R_x$. The part that changes with the sine of the angle gives the dipole:

```math
D = - \frac{\chi \, r^2}{1 + \chi X / 3} \, \frac{q'}{2 k_c s}
```

Away from the pipes on the ice side, the dipoles shift the temperature by $\pi D / s$. This shift, divided by $q'$, is the second term of $R_x$.

**Temperature change along the pipes.** The fluid approaches the ice surface temperature along each circuit. This gives the effectiveness $\varepsilon$ and the conductance $U_p$ between the fluid at the inlet and the depth of the pipes:

```math
\varepsilon = 1 - \exp \left( \frac{-1}{C'' (R_e + R_c)} \right) \qquad U_p = \left( \frac{1}{\varepsilon \, C''} - R_c \right)^{-1} \qquad q''_s = U_p \left( T_{f,in} - T_p \right)
```

$C'' = \dot m c_p / A$ is the heat capacity flow of the fluid per unit of ice area, $R_e = s (R_f + R_w + R_x)$, and $R_c$ is the resistance of the layers between the depth of the pipes and the ice surface.

**Film coefficient.** Brine is viscous at these temperatures. In the example, the mean Reynolds number is 2,046, so the flow is laminar or in transition most of the time. The model uses Hausen (1943) for laminar flow in a circuit of finite length, Gnielinski (1976) for turbulent flow, and linear interpolation between Reynolds numbers of 2300 and 4000 ([Gnielinski 2013](https://doi.org/10.1016/j.ijheatmasstransfer.2013.04.015)). All properties are those of the loop fluid.

### Water on the Ice ###

The heat balance of the ice surface includes the warm water from the resurfacing machine, water that freezes, ice that melts, and water vapor. With enthalpies relative to liquid water at 0°C, the surface has one of three states at the end of a time step:

| State | Ice surface temperature | Heat flux $q''_w$ | Liquid water at the end |
|---|---|---|---|
| Frozen | Below 0°C | All water freezes and cools to the surface temperature | None |
| Wet | 0°C | The heat flux that keeps the surface at 0°C. The warm water and the vapor supply a part of it. The rest comes from freezing water, or it melts ice. | From the mass balance |
| Melted | Above 0°C | The rest of the ice melts, and the water warms up | Mass of the ice layer. More water runs off. |

Sea ice models use the same principle for a melting surface, for example [Winton (2000)](https://www.gfdl.noaa.gov/bibliography/related_files/mw0001.pdf): the surface stays at the melting temperature, and the remaining heat melts ice. Water that does not freeze in one time step stays for the next one. This also describes the start of a season, when the whole ice layer is water that has to freeze.

### Water Vapor ###

The vapor that deposits on the ice comes from the analogy between heat and mass transfer, with the convection coefficient $h_c$ of the surface heat balance and $Le^{2/3} = 0.90$:

```math
\dot m''_v = \frac{h_c}{c_{p,a} \, Le^{2/3}} \left( W_{zone} - W_{sat}(T_i) \right)
```

The same mass leaves the zone air. It enters the moisture balance as an implicit term, as the EMPD and HAMT surfaces do, so a humidistat sees the drying effect of the ice. In dry air the flux is negative and the ice sublimates.

### Control and Sizing ###

The rink requests the flow rate that brings the controlled temperature to its setpoint, between a minimum and the design flow rate. The user selects a constant flow rate, or control of the ice surface temperature, the slab temperature or the fluid outlet temperature. For the ice surface, the model controls the temperature that the present heat fluxes lead to, $T_p + q''_i R_c$, where $q''_i$ is the heat flux from the ice surface into the ice. The surface itself responds to the fluid too slowly for control within a time step, and the flow would switch between zero and the design value.

The design flow rate can be autosized from a design heat extraction rate per area and the loop temperature difference of `Sizing:Plant`. In zone sizing, when no plant runs, the model keeps the ice at its setpoint, so the heating and dehumidification loads include the ice.

### Position in the Program ###

The class `IceRinkData` is a `PlantComponent`, and all data are in `EnergyPlusData`. The existing code calls the model at four points:

| When | Function | Called from |
|---|---|---|
| Start of a zone time step: predict the heat fluxes for the zone load | `InitIceRinkHeatFluxes` | `InitSurfaceHeatBalance` |
| Each plant iteration: flow request, heat extraction, outlet temperature | `IceRinkData::simulate` | Plant manager |
| End of a zone time step: average source, water on the ice, reports | `UpdateIceRinkSourceValAvg` | `UpdateFinalSurfaceHeatBalance` |
| Each surface heat balance: vapor in the zone moisture balance | `AddIceRinkVaporTransfer` | `CalcHeatBalanceInsideSurf` |

The floor receives the average of the heat that the plant loop removed in all system time steps of the zone time step. Nothing accumulates between system time steps, so a repeated or shorter system time step replaces its earlier value.

### Alternatives Considered ###

| Alternative | Reason against it |
|---|---|
| Extend `ZoneHVAC:LowTemperatureRadiant` | It is a system for the comfort of a zone. Fluid properties, pipe resistance, vapor, freezing and resurfacing would all be new code in a widely used model. |
| Extend `SwimmingPool:Indoor` | A pool is a mixed volume of water on top of the floor. A rink needs pipes inside the floor, and a solid layer that can melt and freeze. The new object follows the structure of the pool. |
| Finite difference conduction with a phase change material as ice | It needs at least 20 time steps per hour, and the pipes, the resurfacing water and the vapor would still need a model. |
| EMS or a Python plugin | Each user would have to write and check the model. |
| Effectiveness of the pipes as an input (first draft) | Users cannot know it. It depends on the flow rate, the fluid and the floor. |

### Limits ###

 - The convection coefficient of the ice surface is the largest uncertainty of the load. EnergyPlus calculates 1.8 W/m²-K for the example arena, which is the value for still air. [Karampour (2011)](https://kth.diva-portal.org/smash/get/diva2:478941/FULLTEXT01.pdf) assumed 5 W/m²-K for moving air (p. 44). No direct measurement in a rink was found. With 3 W/m²-K, the heat extraction of the example increases by 20%, and with 5 W/m²-K by 45%. `SurfaceProperty:ConvectionCoefficients` sets the value, which also drives the vapor deposition.
 - The zone air is well mixed. The model does not calculate the layer of cold air above the ice.
 - The ice keeps its thickness, because operators shave it. A melted sheet keeps the conductivity and heat capacity of ice.
 - The fluid does not evaporate in the pipes, so rinks with CO2 or ammonia in the floor are not covered.
 - The floor uses conduction transfer functions with 6 to 12 time steps per hour. The model warns when the time step is too short for them.
 - When the loop temperature floats, for example with the chiller off and the pump on, the loop needs a minimum of 8 plant iterations in `ConvergenceLimits`. The documentation explains this.

## Testing/Validation/Data Sources ##

### Checks of the Method ###

| Part | Compared with | Result |
|---|---|---|
| Conduction around the pipes | Two-dimensional finite element model of 72 floors | Heat flow within 0.3% |
| Inside wall temperature of the pipes | COMSOL results of [Makhnatch (2011)](https://www.diva-portal.org/smash/get/diva2:423649/FULLTEXT01.pdf), pp. 55-59 | -8.01 and -7.08°C (published: -8.00 and -7.03°C) |
| Whole floor for one day with seven resurfacings (Figure 3) | Independent transient model with 0.08 mm cells and 5 s steps | Mean heat extraction 101.5 W/m² (reference: 101.7). RMS difference 0.10 K at the ice surface and 0.02 K at the pipes. |
| Heat balance of the ice for a year | Sum of all heat flows to the ice | 91.06 W/m² (heat extraction: 91.07) |
| Moisture balance of the zone | Zone with a constant source of 1.99 g/s | Difference below 0.001 g/s |
| Season | Break of five days in winter | No flow, heat or vapor during the break. The floor freezes the water again at 183 W/m². |
| Models without a rink | 763 example files with `develop`, design days | Identical results |

![Figure 3](NFP-Indoor_Ice_Rink-Figure03.png)

*Figure 3. The example rink with a constant flow rate on a San Francisco design day.*

There are 18 unit tests. They cover each equation, the three states of the surface water, all control types, zone multipliers, a rink above another zone, zone sizing, the season, and the input errors. The scripts for the comparisons in this section are not in the pull request, but they can be added.

### Measurements in Two Arenas ###

Both comparisons use the measured heat flow into the ice as an input. They test the pipes, the floor, the storage of heat and the plant loop. They do not test the convection coefficient. The measured values were read from the published charts.

**Camillien-Houde arena, Montreal, 16 March 2006** ([Teyssedou 2007](https://spectrum.library.concordia.ca/id/eprint/975635/1/MR40872.pdf), [Teyssedou et al. 2008](https://publications.ibpsa.org/proceedings/esim/2008/papers/esim2008_009_016.pdf)). The inputs are the measured supply temperature, the flow rate, and the heat load from heat flux sensors, which the thesis counts among its less accurate measurements (p. 62). Nothing was fitted. The thesis (p. 117) and [Seghouani (2009)](https://hdl.handle.net/11143/1917) (pp. 32-33) describe the pipes and the concrete differently, and the conductivity of the concrete was not measured. Figure 4 shows both floors with 1.1 and 1.8 W/m-K, and with 25 mm of ice. The mean difference to the measured return temperature is 0.08 to 0.18 K. The slab model of the thesis, which has a factor fitted to this day, has 0.18 K (p. 129). The ice surface is 0.5 to 2.1 K warmer than measured. The infrared sensor has an accuracy of 1.4 K (p. 39), and the higher conductivity gives the better agreement.

![Figure 4](NFP-Indoor_Ice_Rink-Figure04.png)

*Figure 4. Camillien-Houde arena. The supply temperature and the heat load are inputs.*

**Arena in Norrtälje, Sweden, 15 to 16 April 2011** ([Karampour 2011](https://kth.diva-portal.org/smash/get/diva2:478941/FULLTEXT01.pdf), pp. 48-55). The plant was off for ten hours, so this night tests the storage of heat in the floor. The supply temperature is not published. One constant value was fitted to the ice temperature before the stop, and the night is a prediction. The pipe layout is not published either. The model has common pipes that match the measured resistance between the brine and the ice. With the 100 mm of concrete below the pipes that the thesis states, the ice warms by 2.4 K from 20:00 to 05:00, as measured, and the mean difference in the night is 0.26 K.

![Figure 5](NFP-Indoor_Ice_Rink-Figure05.png)

*Figure 5. Norrtälje arena in a night without refrigeration. The band shows 75 to 125 mm of concrete below the pipes.*

### Example Year ###

The brine in the example arena in San Francisco removes 91 W/m² on average. This has the same order of magnitude as the measured loads of the two arenas: 87 W/m² on the day of Figure 4, and 79 W/m² in Norrtälje on 15 March 2011 ([Karampour 2011](https://kth.diva-portal.org/smash/get/diva2:478941/FULLTEXT01.pdf), Table 7). The buildings and climates are different, so this is not a validation. Long-wave radiation is 47% of the heat. With 5 W/m²-K at the ice it would be 31%, and the heat balance for Norrtälje in the same table has 23%. The ice surface stays between -5.0 and -4.1°C, and the simulation takes 3 seconds.

![Figure 6](NFP-Indoor_Ice_Rink-Figure06.png)

*Figure 6. Heat that the brine removes from the example rink, by source.*

## Input Output Reference Documentation ##

The pull request has a new section, IceRink:Indoor, in `doc/input-output-reference/src/overview/group-internal-gains-people-lights-other.tex`. It describes the fields and outputs, the other objects that a rink needs, and recommendations for a real arena.

## Input Description ##

```
IceRink:Indoor,
       \memo Indoor ice rink with a cold fluid in pipes in the floor. The rink floor is a zone surface that uses a
       \memo ConstructionProperty:InternalHeatSource at the depth of the pipes. The inside layer of its construction is the ice.
       \memo Connect the rink to the demand side of a PlantLoop with a glycol or a brine.
       \min-fields 16
  A1,  \field Name
       \required-field
       \type alpha
       \reference-class-name validBranchEquipmentTypes
       \reference validBranchEquipmentNames
  A2,  \field Availability Schedule Name
       \note Zero means that there is no ice: no fluid flow, resurfacing or vapor deposition.
       \note Any other value means that the rink has ice. If this field is blank, the rink always has ice.
       \type object-list
       \object-list ScheduleNames
  A3,  \field Rink Surface Name
       \required-field
       \note Floor surface of the rink. The area of the surface is the area of the ice.
       \type object-list
       \object-list FloorSurfaceNames
  A4,  \field Fluid Inlet Node Name
       \required-field
       \type node
  A5,  \field Fluid Outlet Node Name
       \required-field
       \type node
  N1,  \field Design Fluid Flow Rate
       \type real
       \units m3/s
       \ip-units gal/min
       \minimum> 0.0
       \autosizable
       \default autosize
  N2,  \field Design Heat Extraction Rate per Area
       \note Per unit of ice area. It is only used to autosize the Design Fluid Flow Rate.
       \type real
       \units W/m2
       \minimum> 0.0
       \default 190.0
  N3,  \field Minimum Fluid Flow Fraction
       \note Fraction of the Design Fluid Flow Rate that circulates when the rink needs less cooling.
       \type real
       \minimum 0.0
       \maximum 1.0
       \default 0.0
  N4,  \field Pipe Inside Diameter
       \type real
       \units m
       \ip-units in
       \minimum> 0.0
       \default 0.0204
  N5,  \field Pipe Outside Diameter
       \type real
       \units m
       \ip-units in
       \minimum> 0.0
       \default 0.025
  N6,  \field Pipe Thermal Conductivity
       \type real
       \units W/m-K
       \minimum> 0.0
       \default 0.33
  N7,  \field Pipe Circuit Length
       \note Length of pipe between the supply header and the return header.
       \type real
       \units m
       \minimum> 0.0
       \default 120.0
  A6,  \field Temperature Control Type
       \note ConstantFlow always uses the Design Fluid Flow Rate. The other types change the flow rate
       \note to keep a temperature at the setpoint.
       \type choice
       \key ConstantFlow
       \key IceSurfaceTemperature
       \key SlabTemperature
       \key FluidOutletTemperature
       \default IceSurfaceTemperature
  A7,  \field Temperature Setpoint Schedule Name
       \note Required unless the Temperature Control Type is ConstantFlow. Values are in degrees C.
       \type object-list
       \object-list ScheduleNames
  A8,  \field Resurfacing Schedule Name
       \note Number of resurfacings per hour. If this field is blank, there is no resurfacing.
       \type object-list
       \object-list ScheduleNames
  N8,  \field Resurfacing Water Depth
       \note Volume of water for one resurfacing divided by the area of the ice.
       \type real
       \units m
       \ip-units in
       \minimum> 0.0
       \default 0.00025
  N9;  \field Resurfacing Water Temperature
       \note Temperature of the water when it reaches the ice, which is lower than in the tank of the resurfacer.
       \type real
       \units C
       \minimum 0.0
       \maximum 100.0
       \default 30.0
```

## Outputs Description ##

| Output variable | Units | Time step |
|---|---|---|
| Ice Rink Fluid Inlet Temperature | C | HVAC |
| Ice Rink Fluid Outlet Temperature | C | HVAC |
| Ice Rink Fluid Mass Flow Rate | kg/s | HVAC |
| Ice Rink Pipe Reynolds Number | - | HVAC |
| Ice Rink Heat Extraction Rate, Energy | W, J | HVAC |
| Ice Rink Ice Surface Temperature | C | Zone |
| Ice Rink Slab Temperature | C | Zone |
| Ice Rink Vapor Deposition Rate, Mass | kg/s, kg | Zone |
| Ice Rink Vapor Deposition Heat Transfer Rate, Energy | W, J | Zone |
| Ice Rink Resurfacing Water Volume | m3 | Zone |
| Ice Rink Surface Water Heat Transfer Rate, Energy | W, J | Zone |
| Ice Rink Surface Water Mass | kg | Zone |
| Ice Rink Unfrozen Time | hr | Zone |

The heat extraction energy is on the PlantLoopCoolingDemand meter.

## Engineering Reference ##

The pull request has a new section, Indoor Ice Rink, in `doc/engineering-reference/src/simulation-models-encyclopedic-reference-003/indoor-ice-rink.tex`. It contains all equations, the solution procedure and the assumptions.

## Example File and Transition Changes ##

`testfiles/IceRinkIndoor.idf` is a new example: a community arena with a rink of 1586 m², calcium chloride brine, a chiller, seven resurfacings per day, and dehumidification. It is in `testfiles/CMakeLists.txt`, and it runs without warnings. The proposal adds an object and changes no existing input, so no transition is needed.

## Scope and Timeline ##

 - **In scope:** the object, the outputs, the documentation, the example and the unit tests above. All of them are in the pull request.
 - **Not in scope:** fluids that evaporate in the pipes, a second layer of pipes for frost protection, changes of the ice thickness, a separate air temperature above the ice, and outdoor rinks.
 - **Target:** EnergyPlus 27.1, if the team approves the proposal and the review is complete before the feature freeze. If not, the next release.

## Questions from the Earlier Reviews ##

| Question | Pull request | Answer |
|---|---|---|
| Summarize the documents that the proposal refers to | #7155 | The equations and results are in this document and in the Engineering Reference. |
| Is anything special needed for humidity control? | #7155 | The ice removes vapor from the zone air. Humidistats and dehumidifiers work as in any zone. |
| What is the effect of resurfacing? | #7155 | It is part of the heat balance of the ice. In the example it is 10% of the load. |
| Internal source construction, with the surface area as the rink area? | #7155 | Yes. |
| Relation to `SwimmingPool:Indoor`? | #7155 | Same structure and IDD group, separate physics. See the alternatives. |
| Existing or dedicated refrigeration components? | #7155 | Existing components. The rink works with any chiller on a plant loop. |
| How are refrigerants included? | #7155 | Any brine or glycol through `FluidProperties:*`. Evaporation in the pipes is not in scope. |
| Zone or HVAC time step? | #7155 | The fluid side uses the HVAC time step. The floor uses its average over the zone time step. |
| Do the brine pumps stay on? | #7155 | The user decides, with the minimum flow fraction or with a constant flow rate. |
| Exposed brine piping and its insulation? | #7155 | `Pipe:Indoor` |
| How is the required flow rate calculated? | #7155 | By iteration on the controlled temperature, to 0.001 K. |
| What is the maximum heat flux? | #7155 | It follows from the design flow rate and the fluid temperature. If it is too small, the ice melts and a warning appears. |
| Does it handle melting? | #7155 | Yes. |
| Arenas with other activities? | #7155 | The availability schedule removes the ice and the cooling. The floor construction stays the same. |
| Is much iteration warranted? | #7155 | The floor is solved directly in each plant iteration. At the end of a zone time step there are at most 5 passes, for the long-wave radiation. |
| One plant component with its own data, no static variables, no duplicated code | #7536 | One `PlantComponent` structure and one calculation for all control types. |
| What if the HVAC time step is repeated with another length? | #7536 | The new value replaces the earlier one. Nothing accumulates. |
| Clear field names, choices and output names | #9030 | Full names without acronyms, in the common style. |
| Documentation, unit tests, and an example that runs without warnings | #9030 | All are in the pull request. |

## References ##

Claesson, J. and G. Hellström. 2011. Multipole method to calculate borehole thermal resistances in a borehole heat exchanger. HVAC&R Research 17(6), 895-911. [doi:10.1080/10789669.2011.609927](https://doi.org/10.1080/10789669.2011.609927)

EQUA. Ice Rinks and Pools, extension of IDA ICE. [equa.se](https://www.equa.se/fr/ida-ice-5/extensions/ice-rinks-and-pools)

FCM. 2026. Green Buildings Pathway, Guidance Document. Federation of Canadian Municipalities, Green Municipal Fund. [PDF](https://media.fcm.ca/documents/programs/gmf/smb-green-buildings-pathway-feasibility-study-guidance-gmf)

Feistel, R. and W. Wagner. 2006. A new equation of state for H2O ice Ih. Journal of Physical and Chemical Reference Data 35(2), 1021-1047. [doi:10.1063/1.2183324](https://doi.org/10.1063/1.2183324)

Gnielinski, V. 1976. New equations for heat and mass transfer in turbulent pipe and channel flow. International Chemical Engineering 16, 359-368.

Gnielinski, V. 2013. On heat transfer in tubes. International Journal of Heat and Mass Transfer 63, 134-140. [doi:10.1016/j.ijheatmasstransfer.2013.04.015](https://doi.org/10.1016/j.ijheatmasstransfer.2013.04.015)

Hausen, H. 1943. Darstellung des Wärmeüberganges in Rohren durch verallgemeinerte Potenzbeziehungen. Zeitschrift des Vereines Deutscher Ingenieure, Beiheft Verfahrenstechnik 4, 91-98.

Karampour, M. 2011. Measurement and Modelling of Ice Rink Heat Loads. Master of Science Thesis EGI-2011-094MSC. KTH Royal Institute of Technology, Stockholm. [PDF](https://kth.diva-portal.org/smash/get/diva2:478941/FULLTEXT01.pdf)

Kaya, R. 2017. Energy Usage in Ice Rink Resurfacing. Master of Science Thesis EGI_2017-005 MSC. KTH Royal Institute of Technology, Stockholm. [PDF](https://www.ekanalys.se/_files/ugd/bbc3c3_d769c34f555a401698e311a5040172c7.pdf)

Koschenz, M. and B. Lehmann. 2000. Thermoaktive Bauteilsysteme tabs. EMPA, Dübendorf, Switzerland.

Lawrence Berkeley National Laboratory and J. J. Hirsch & Associates. 2014. DOE-2.2, Volume 2: Dictionary. [PDF](https://doe2.com/Download/DOE-22/DOE22Vol2-Dictionary_48r.pdf)

Makhnatch, P. 2011. Technology and Energy Inventory of Ice Rinks. Master of Science Thesis EGI-2011-075MSC. KTH Royal Institute of Technology, Stockholm. [PDF](https://www.diva-portal.org/smash/get/diva2:423649/FULLTEXT01.pdf)

Morrison Hershfield. 2019. BC Energy Step Code Development for Public Sector Buildings. Province of British Columbia. [PDF](https://www2.gov.bc.ca/assets/gov/farming-natural-resources-and-industry/construction-industry/building-codes-and-standards/step-code-resources/reports-and-guides/bc-step-code-public-sector-buildings-report-rev2_1.pdf)

Mun, J. and M. Krarti. 2011. An ice rink floor thermal model suitable for whole-building energy simulation analysis. Building and Environment 46(5), 1087-1093. [doi:10.1016/j.buildenv.2010.11.008](https://doi.org/10.1016/j.buildenv.2010.11.008)

Seghouani, L. 2009. Analyse des interactions énergétiques entre un aréna et son système de réfrigération. PhD thesis. Université de Sherbrooke. [Web page](https://hdl.handle.net/11143/1917)

Solar Energy Laboratory et al. 2005. TRNSYS 16, Volume 6: Multizone Building Modeling with Type 56 and TRNBuild. University of Wisconsin-Madison. [PDF](https://web.mit.edu/parmstr/Public/Documentation/06-MultizoneBuilding.pdf)

Statistics Canada. 2016. Survey of Energy Consumption of Arenas, 2014. The Daily, August 30. [Web page](https://www150.statcan.gc.ca/n1/daily-quotidien/160830/dq160830d-eng.htm)

Teyssedou, G. 2007. Computer Model of the Refrigeration System of an Ice Rink. Master of Applied Science Thesis. Concordia University, Montreal. [PDF](https://spectrum.library.concordia.ca/id/eprint/975635/1/MR40872.pdf)

Teyssedou, G., R. Zmeureanu and D. Giguère. 2008. Computer model of the refrigeration system of an ice rink. eSim 2008, 9-16. [PDF](https://publications.ibpsa.org/proceedings/esim/2008/papers/esim2008_009_016.pdf)

Winton, M. 2000. A reformulated three-layer sea ice model. Journal of Atmospheric and Oceanic Technology 17(4), 525-531. [PDF](https://www.gfdl.noaa.gov/bibliography/related_files/mw0001.pdf)
