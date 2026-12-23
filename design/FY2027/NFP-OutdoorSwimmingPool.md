Outdoor Swimming Pool Object
================

**Paul Caicedo**

 - Original Date: December 22, 2026
 - Revision Date: none yet

This proposal and the prototype that goes with it were drafted with Claude Code (Anthropic) under the author's direction.


## Justification for New Feature ##

Issue [#8440](https://github.com/NatLabRockies/EnergyPlus/issues/8440) asks for an outdoor swimming pool object. EnergyPlus can model an indoor pool with `SwimmingPool:Indoor`, but there is no object for a heated pool that is exposed to the weather. Outdoor pools and hot tubs are common in hotels, apartment buildings, recreation centers and schools. A heated outdoor pool can use as much heat as a large part of the building it belongs to, so leaving it out understates the energy use of the site and the size of the heating plant.

Two existing objects look close, but neither can do this:

| Object | Why it does not fit |
|---|---|
| `SwimmingPool:Indoor` | The pool is the inside face of a zone floor. Its heat balance needs a zone, a floor construction and CTF conduction. It does not see sun, sky or wind, and its evaporation equation has no wind term. |
| `GroundHeatExchanger:Pond` | It is a condenser-loop heat exchanger with tubes under water. It has no setpoint, cover, makeup water, swimmers or shading. |

Today users work around the gap with a separate pool program and a scheduled plant load. The load then no longer follows the weather file, the pool cannot fall below its setpoint when the plant is too small, and every change means another trip outside EnergyPlus.


## E-mail and  Conference Call Conclusions ##

Not discussed yet.


## Overview ##

The proposal adds one object, `SwimmingPool:Outdoor`. It is a well-mixed body of water that:

- exchanges heat with the outdoor air, sky, sun and ground;
- sits on the demand side of a plant loop, which heats it to a scheduled setpoint;
- can have a scheduled cover, swimmers, makeup water and extra water changes.

The object is not part of any thermal zone, so it does not change the zone or surface heat balance. A model without the object gives the same results as before.

**In scope:** pools, hot tubs and other open heated water, in ground or above ground, at grade or on a roof.

**Out of scope for this proposal:** rain and snow on the water, ice, temperature layers in the water, cooling the pool or using it as a heat sink, and autosizing of the heating flow. The water does not get colder than 0 °C, and a warning tells the user if this happens to a pool that should be heated. Filter pumps run on their own schedule, so they stay in `Exterior:FuelEquipment`.

**Timing:** the code, tests and documentation exist as a prototype. Their review can start when this proposal is accepted, with version 27.1 as the target.


## Approach ##

### Heat balance ###

The water has one temperature, `Tw`. Over each system time step:

```
C (Tw - Tw,old) / dt = Qplant + Qsolar + Qpeople - Qevap - Qconv - Qlw - Qcover - Qmakeup - Qbasin
```

All terms on the right use the temperature at the end of the step, so the balance closes exactly and stays stable for shallow water and long steps. The equation is solved by Newton's method, with bisection as a backup. The starting temperature is saved when the simulation moves to a new system time step, in the same way as `WaterThermalTanks`, so repeated plant iterations and shortened time steps start from the same point.

| Term | Method |
|---|---|
| Evaporation | `he (psat(Tw) - pa)` on the uncovered area. `he` comes from one of four published wind functions (next section). Condensation on the water is ignored. |
| Convection | Bowen ratio: `hc = 61.3 (P / 101325) he`, in W/m2-K with `he` in W/m2-Pa (Bowen 1926, as used by Woolley et al. 2011). |
| Longwave | Exchange with the sky and with surroundings at outdoor air temperature. The share of each uses the sky view factor of the pool surface. The emittance of the water is 0.9, as in `GroundHeatExchanger:Pond` and TRNSYS Type 344. |
| Solar | Incident solar times an absorptance of 0.85 by default. |
| Cover | A steady heat balance on the top of the cover (sun, sky, air and conduction to the water), as in TRNSYS Type 344. No evaporation under the cover. |
| Makeup water | Replaces the evaporated water, plus a scheduled water change. Enters at the mains temperature or a scheduled temperature. |
| Swimmers | Number of people times a schedule and a heat gain per person. |
| Basin | No loss by default. In the ground: thermal resistance of the basin in series with the shape factor of a box in the soil, with an undisturbed ground temperature model (Woolley et al. 2011). Outdoors: thermal resistance of the basin, for above-ground pools and tubs. |

### Sun, shade and wind ###

If the user names a horizontal shading surface (for example `Shading:Site:Detailed`) as the water surface, the pool uses the incident solar and the sky view factor that EnergyPlus already calculates for that surface. Shade from the building is then automatic. Solar collectors and photovoltaics use shading surfaces in the same way today. Without a surface, the pool sees the full unshaded horizontal solar.

Wind and air temperature come from the site terrain profile at the height that the chosen evaporation equation was made for, measured from the water surface. The field Wind Speed Multiplier lowers the wind for pools behind walls, fences or hedges. This matters: at a garden pool in California, the wind of the weather station was still too high after the usual corrections for height and terrain, with an RMS error of 1.6 m/s (Woolley et al. 2011). Ruiz and Martínez (2010) also found that the pool temperature depends strongly on the wind at the water surface.

### Evaporation methods ###

Evaporation is the largest loss, and published equations do not agree with each other. All four methods below have the same form, so one function covers them:

```
he = Fa ( a + b V^n + c max(dTv, 0)^(1/3) )
```

`V` is the wind speed at height `z` above the water. `dTv` is the virtual temperature difference between the water surface and the air, in K; it stands for the buoyancy of the warm, moist air above the water. `Fa` is the scheduled activity factor (1.0 for undisturbed water). As in TRNSYS Type 344, it applies to evaporation and convection.

| Key | a | b | n | c | z (m) | Source |
|---|---|---|---|---|---|---|
| `RyanHarleman` (default) | 0 | 0.032 | 1 | 0.027 | 2 | Cooling ponds. Ryan et al. (1974), coefficients as given by Henderson-Sellers (1981) |
| `SmithLofJones` | 0.0638 | 0.0669 | 1 | 0 | 0.3 | Unused heated outdoor pool. Smith et al. (1994) |
| `Richter` | 0.0506 | 0.0669 | 0.5 | 0 | 3 | Used by TRNSYS Type 344 (Auer 1996) |
| `McMillan` | 0.0360 | 0.0250 | 1 | 0 | 3 | Lake used for cooling. McMillan (1971), as used by Woolley et al. (2011) for a pool |

Units are W/m2-Pa with `V` in m/s. For the activity factor, the documentation refers to TRNSYS Type 344: 1 plus 3 times the number of swimmers per m2.

**Why `RyanHarleman` is the default.** It is the only one of the four that responds to the temperature difference between water and air. That matters because this object must work for a 27 °C pool in July and a 38 °C hot tub in January. Almanza and Lara (1994, cited by Sartori 2000) already used it for a heated swimming pool. With no wind, its buoyancy term alone comes close to the coefficients that were fitted to three very different water bodies:

| Measured case | Conditions assumed for the check | Fitted to measurements | `RyanHarleman` |
|---|---|---|---|
| Lake used for cooling, Wales (McMillan 1971) | water 2 K warmer than the air | 0.036 | 0.037 |
| Unused outdoor pool, Colorado (Smith et al. 1994) | water 29 °C, air 15 to 20 °C | 0.064 | 0.064 to 0.071 |
| Hotel pool in winter, Quebec (Nouanegue et al. 2011) | water 36.7 °C, air -10 to 0 °C | 0.099 | 0.095 to 0.102 |
| Two public pools in use, Germany (Hahne and Kübler 1994, cited by Sartori 2000) | water 23 °C, air 10 to 20 °C | 0.080 | 0.045 to 0.067 |

The last row is higher because the pools were in use. In the model, the activity factor accounts for the swimmers.

**The choice matters.** Hahne and Kübler found that published equations differ from measured losses by a factor of up to 2 to 2.5 (Sartori 2000). The example file shows the same spread. It is a pool of 72 m2 in Chicago at 27 °C from May 15 to September 15, covered at night:

| Method | Heat from the plant loop in a year |
|---|---|
| `McMillan` | 16.6 MWh |
| `RyanHarleman` | 24.8 MWh |
| `Richter` | 35.4 MWh |
| `SmithLofJones` | 38.8 MWh |

`RyanHarleman` is in the middle, but well below the equation that was measured on a pool. The reason is the wind: `SmithLofJones` responds more to it, and in summer the water is only a little warmer than the air, so there is less buoyancy. This is the first question for the reviewers.

The ASHRAE equation for pools is not offered. It is meant for pools in use, and Smith et al. (1994) measured only 72 to 82 % of it.

### Heating control ###

The pool first solves the balance with no flow. If the water would stay at or above the setpoint, it asks for no flow. Otherwise it asks for the flow that brings the water to the setpoint at the end of the step, up to the maximum flow. If the loop water is colder than the setpoint, it can still warm the pool. The pool then asks for the maximum flow if the loop water, or the setpoint of the loop, is warmer than the unheated pool. The loop water leaves at the pool temperature, as in `SwimmingPool:Indoor`. A setpoint of 0 °C means that the pool is closed and not heated.

A pool heat exchanger can be modeled with `HeatExchanger:FluidToFluid` between the heating loop and a pool loop.

### Code ###

- New files `OutdoorSwimmingPool.hh` and `OutdoorSwimmingPool.cc` with one `PlantComponent` struct and one state struct. The indoor pool code is not touched.
- Registration of the new plant equipment type: `Plant/Enums.hh`, `Plant/Component.hh`, `Plant/DataPlant.hh`, `Plant/PlantManager.cc`, `DataLoopNode.hh` and `BranchNodeConnections.cc`.
- `SurfaceGeometry.cc`, `SetupShadeSurfacesForSolarCalcs`: add the pool to the objects that need incident solar on a shading surface.
- `HeatBalanceManager.cc`, `CheckValidSimulationObjects`: allow a model with only shading surfaces and a pool.


## Testing/Validation/Data Sources ##

The prototype is complete, so these are results and not only plans.

### Unit tests ###

There are 16 new unit tests, and they run 99 % of the lines of the new source file. They cover the input, its defaults and errors, the four evaporation methods, every term of the heat balance, the cover, the ground, the flow control, repeated and shortened time steps, shading, the wind at the height of the water, freezing and the connection to the plant. The expected values were calculated by hand or with a separate Python model. All 2,638 unit tests of EnergyPlus pass.

### Comparison with a separate model ###

A Python model with the same published equations but its own code ran the example file for a full year in steps of 10 minutes. It uses Runge-Kutta integration, other functions for vapor pressure and latent heat, and its own wind profile, soil temperature and sky view factor. Only the weather, the sun on the pool surface and the temperature of the heating water come from EnergyPlus.

| Method | Heating, EnergyPlus | Heating, Python | Difference | RMS difference of the water temperature |
|---|---|---|---|---|
| `RyanHarleman` | 24,777 kWh | 24,816 kWh | 0.16 % | 0.005 K |
| `SmithLofJones` | 38,807 kWh | 38,862 kWh | 0.14 % | 0.006 K |
| `Richter` | 35,362 kWh | 35,406 kWh | 0.13 % | 0.006 K |
| `McMillan` | 16,623 kWh | 16,641 kWh | 0.11 % | 0.002 K |

### Comparison with measured pools ###

The weather during the measurements is not published, so these runs use the typical year of a nearby weather station. They show that the results are plausible. They are not a validation.

| Pool | Measured or reported | EnergyPlus |
|---|---|---|
| Hotel pool in Mont-Tremblant, Quebec, 30 m2 at 36.7 °C, February 19 to March 24 (Nouanegue et al. 2011) | 41.6 kW on average | `RyanHarleman` 32.4 kW, `Richter` 29.7 kW, `SmithLofJones` 27.8 kW, `McMillan` 20.7 kW, all without swimmers and air jets. With the equation that the authors fitted to this pool, the same weather gives 36.7 kW. |
| Unused pool in Fort Collins, Colorado, at 29 °C (Smith et al. 1994), two nights | 56 % evaporation, 26 % radiation, 18 % convection | `RyanHarleman`: 62 %, 23 % and 15 % (median of 61 nights in August and September, Boulder) |
| Unheated garden pool in Davis, California, April 29 to June 22 (Woolley et al. 2011) | 51 % sun, 26 % longwave, 20 % evaporation, 2 % convection, 1 % ground | `McMillan`, as in the paper: 49, 14, 32, 5 and 0 % with the wind of the weather file (Fresno); 51, 22, 23, 3 and 1 % with calm air and some shade, as in that garden |

### Special cases ###

These cases ran without errors, and the heat balance closes in every time step, except where the water reaches 0 °C: a boiler that is too small, a loop that is colder than the setpoint, an autosized loop, a hot tub at 39 °C all year, two pools on one loop, and a pool on the hot water loop of an office with an air system (`5ZoneAirCooled`). Between 1 and 60 time steps per hour, the heating of the example changes by less than 1.5 %.

### Existing models ###

831 example files ran on their design days with the program before and after the change. 766 of them completed in both versions, and their outputs are the same, line by line. The other 65 need ExpandObjects, Python plugins or other tools that were not part of this build, or stop on purpose.


## Input Output Reference Documentation ##

A new section for `SwimmingPool:Outdoor` in the group for exterior equipment, with all fields, an IDF example and all outputs. It notes that the activity factors of the indoor and the outdoor pool are on different scales. The text for the indoor pool gets a pointer to the new object.


## Input Description ##

New object in the group Exterior Equipment, after `Exterior:WaterEquipment`:

```
SwimmingPool:Outdoor,
       \memo Models a swimming pool, hot tub or other open water that is exposed to the weather and heated by
       \memo a plant loop. The pool is not part of any zone and does not affect building loads.
       \min-fields 8
  A1 , \field Name
       \required-field
       \type alpha
       \reference-class-name validBranchEquipmentTypes
       \reference validBranchEquipmentNames
  A2 , \field Surface Name
       \note Name of a horizontal shading surface that stands for the water surface, for example a Shading:Site:Detailed.
       \note It sets the height of the water above the ground and lets buildings shade the water from the sun and sky.
       \note If blank, the water is at ground level and nothing shades it.
       \type object-list
       \object-list AllShadingSurfNames
  N1 , \field Water Surface Area
       \note If autocalculate, this is the area of the surface. Required if Surface Name is blank.
       \type real
       \units m2
       \minimum> 0.0
       \autocalculatable
       \default autocalculate
  N2 , \field Average Depth
       \required-field
       \type real
       \units m
       \minimum> 0.0
  A3 , \field Water Inlet Node Name
       \required-field
       \type node
  A4 , \field Water Outlet Node Name
       \required-field
       \type node
  N3 , \field Maximum Water Flow Rate
       \required-field
       \note Largest flow of heating water from the plant loop.
       \type real
       \units m3/s
       \ip-units gal/min
       \minimum> 0.0
  A5 , \field Setpoint Temperature Schedule Name
       \required-field
       \note Water temperature to maintain (C). The pool is only heated, never cooled.
       \note Use 0 when the pool is closed and not heated.
       \type object-list
       \object-list ScheduleNames
  A6 , \field Evaporation Method
       \note Published equation for the effect of wind and temperature on evaporation. See the Engineering Reference.
       \type choice
       \key RyanHarleman
       \key SmithLofJones
       \key Richter
       \key McMillan
       \default RyanHarleman
  A7 , \field Activity Factor Schedule Name
       \note Multiplies evaporation and convection from the open water to account for splashing and waves.
       \note 1.0 is undisturbed water. If blank, 1.0 at all times.
       \type object-list
       \object-list ScheduleNames
  N4 , \field Wind Speed Multiplier
       \note Reduces the wind over the water if walls, fences or hedges shelter the pool. 1.0 is no extra shelter.
       \type real
       \minimum 0.0
       \default 1.0
  N5 , \field Water Solar Absorptance
       \note Fraction of the incident solar radiation that heats the water.
       \type real
       \minimum 0.0
       \maximum 1.0
       \default 0.85
  A8 , \field Cover Schedule Name
       \note Fraction of the water surface that is covered (0.0 to 1.0). If blank, the pool has no cover.
       \type object-list
       \object-list ScheduleNames
  N6 , \field Cover Thermal Resistance
       \note Does not include the air film. The default is a plastic sheet 3 mm thick.
       \type real
       \units m2-K/W
       \minimum> 0.0
       \default 0.015
  N7 , \field Cover Solar Absorptance
       \type real
       \minimum 0.0
       \maximum 1.0
       \default 0.7
  N8 , \field Cover Solar Transmittance
       \note The sum of Cover Solar Absorptance and Cover Solar Transmittance must not exceed 1.0.
       \type real
       \minimum 0.0
       \maximum 1.0
       \default 0.0
  N9 , \field Cover Thermal Absorptance
       \type real
       \minimum 0.0
       \maximum 1.0
       \default 0.9
  A9 , \field Makeup Water Temperature Schedule Name
       \note If blank, the makeup water has the water mains temperature.
       \type object-list
       \object-list ScheduleNames
  N10, \field Peak Water Change Flow Rate
       \note Water replaced for reasons other than evaporation, such as filter backwash, dilution and splash-out.
       \type real
       \units m3/s
       \ip-units gal/min
       \minimum 0.0
       \default 0.0
  A10, \field Water Change Flow Rate Fraction Schedule Name
       \note If blank, 1.0 at all times.
       \type object-list
       \object-list ScheduleNames
  N11, \field Maximum Number of People
       \type real
       \minimum 0.0
       \default 0.0
  A11, \field People Schedule Name
       \note Fraction of Maximum Number of People. If blank, 1.0 at all times.
       \type object-list
       \object-list ScheduleNames
  N12, \field Heat Gain per Person
       \note Heat that one person gives to the water.
       \type real
       \units W/person
       \minimum 0.0
       \default 150.0
  A12, \field Basin Boundary Condition
       \note What is on the outside of the basin floor and walls. Adiabatic ignores the heat loss through the basin.
       \type choice
       \key Adiabatic
       \key Ground
       \key Outdoors
       \default Adiabatic
  N13, \field Basin Thermal Resistance
       \note From the water to the outside of the basin, with the air film if the basin is outdoors. Not used if Adiabatic.
       \note The default is about 200 mm of concrete.
       \type real
       \units m2-K/W
       \minimum> 0.0
       \default 0.15
  N14, \field Soil Thermal Conductivity
       \note Only used if Basin Boundary Condition is Ground.
       \type real
       \units W/m-K
       \minimum> 0.0
       \default 1.5
  A13, \field Undisturbed Ground Temperature Model Type
       \note Required if Basin Boundary Condition is Ground.
       \type choice
       \key Site:GroundTemperature:Undisturbed:FiniteDifference
       \key Site:GroundTemperature:Undisturbed:KusudaAchenbach
       \key Site:GroundTemperature:Undisturbed:Xing
  A14, \field Undisturbed Ground Temperature Model Name
       \note Required if Basin Boundary Condition is Ground.
       \type object-list
       \object-list UndisturbedGroundTempModels
  A15; \field End-Use Subcategory
       \note Any text may be used here to categorize the end-uses in the ABUPS End Uses by Subcategory table.
       \type alpha
       \retaincase
       \default General
```

No existing object changes.


## Outputs Description ##

New output variables, reported for each pool in each system time step:

```
HVAC,Average,Outdoor Pool Water Temperature [C]
HVAC,Average,Outdoor Pool Inlet Water Temperature [C]
HVAC,Average,Outdoor Pool Inlet Water Mass Flow Rate [kg/s]
HVAC,Average,Outdoor Pool Water Heating Rate [W]
HVAC,Sum,Outdoor Pool Water Heating Energy [J]
HVAC,Average,Outdoor Pool Solar Heat Gain Rate [W]
HVAC,Sum,Outdoor Pool Solar Heat Gain Energy [J]
HVAC,Average,Outdoor Pool People Heat Gain Rate [W]
HVAC,Sum,Outdoor Pool People Heat Gain Energy [J]
HVAC,Average,Outdoor Pool Evaporative Heat Loss Rate [W]
HVAC,Sum,Outdoor Pool Evaporative Heat Loss Energy [J]
HVAC,Average,Outdoor Pool Convective Heat Loss Rate [W]
HVAC,Sum,Outdoor Pool Convective Heat Loss Energy [J]
HVAC,Average,Outdoor Pool Longwave Radiation Heat Loss Rate [W]
HVAC,Sum,Outdoor Pool Longwave Radiation Heat Loss Energy [J]
HVAC,Average,Outdoor Pool Cover Heat Loss Rate [W]
HVAC,Sum,Outdoor Pool Cover Heat Loss Energy [J]
HVAC,Average,Outdoor Pool Makeup Water Heat Loss Rate [W]
HVAC,Sum,Outdoor Pool Makeup Water Heat Loss Energy [J]
HVAC,Average,Outdoor Pool Basin Heat Loss Rate [W]
HVAC,Sum,Outdoor Pool Basin Heat Loss Energy [J]
HVAC,Average,Outdoor Pool Heat Storage Rate [W]
HVAC,Sum,Outdoor Pool Heat Storage Energy [J]
HVAC,Average,Outdoor Pool Makeup Water Volume Flow Rate [m3/s]
HVAC,Sum,Outdoor Pool Makeup Water Volume [m3]
HVAC,Sum,Outdoor Pool Makeup Mains Water Volume [m3]
HVAC,Average,Outdoor Pool Makeup Water Temperature [C]
HVAC,Average,Outdoor Pool Covered Fraction []
HVAC,Average,Outdoor Pool Cover Surface Temperature [C]
HVAC,Average,Outdoor Pool Local Wind Speed [m/s]
```

A heat loss is positive if heat leaves the water. The heating energy goes to the meter for the heating demand of plant loops and the makeup water to the meters for water and mains water, all under the end use "Water Systems" and the subcategory of the pool. The energy use of the boiler or heat pump and of the pumps is reported by their own objects, as for other plant loops.


## Engineering Reference ##

A new section, "Outdoor Swimming Pool", after "Indoor Swimming Pool", with the equations above, the table of evaporation coefficients, the comparison for still air, the cover balance, the ground shape factor, the control logic and the limits of the model.


## Example File and Transition Changes ##

- New example file `OutdoorSwimmingPool.idf`: a heated pool next to a building that shades it, with a gas boiler, a night cover, swimmers, a summer season and a filter pump. The building is only shading surfaces, so the file has no zones and runs in about a second.
- No transition changes. The object is new.


## Open Questions for Reviewers ##

1. **Default evaporation method.** Is `RyanHarleman` the right default, or does the team prefer the equation that was measured on a pool (`SmithLofJones`)? In the example, `SmithLofJones` gives 57 % more heating.
2. **Wind height for `SmithLofJones`.** Later papers report that the wind was measured 0.3 m above the water. This still has to be checked in the paper itself.
3. **Richter coefficients.** TRNSYS Type 344 uses 0.0506 and 0.0669. The review by Li et al. (2021) lists 0.0423 and 0.0565 for Richter (1979), about 16 % lower. The proposal follows TRNSYS because its manual also gives the wind height.
4. **Name and place.** `SwimmingPool:Outdoor` in the Exterior Equipment group, or next to `SwimmingPool:Indoor` in Internal Gains?


## References ##

- Auer, T. 1996. TRNSYS-Type 344: Assessment of an indoor or outdoor swimming pool. Transsolar Energietechnik GmbH. https://trnsys.de/static/26bc4ce41fd74016a4bcfaac54023e10/type344_en.pdf
- Bowen, I.S. 1926. The ratio of heat losses by conduction and by evaporation from any water surface. Physical Review 27: 779-787.
- Hahne, E., Kübler, R. 1994. Monitoring and simulation of the thermal performance of solar heated outdoor swimming pools. Solar Energy 53(1): 9-19. Its results are taken from Sartori (2000).
- Henderson-Sellers, B. 1981. Modelling evaporation from reservoirs. Hydrological Sciences Bulletin 26(4): 363-367. https://doi.org/10.1080/02626668109490900
- Li, Y., Nord, N., Huang, G., Li, X. 2021. Swimming pool heating technology: A state-of-the-art review. Building Simulation 14: 421-440. https://doi.org/10.1007/s12273-020-0669-3
- McMillan, W. 1971. Heat dispersal: Lake Trawsfynydd cooling studies. Symposium on Freshwater Biology and Electrical Power Generation, Part 1: 41-80.
- Nouanegue, H.F., Sansregret, S., Le Lostec, B., Daoud, A. 2011. Energy model validation of heated outdoor swimming pools in cold weather. Building Simulation 2011, Sydney: 2463-2468. https://publications.ibpsa.org/proceedings/bs/2011/papers/bs2011_1769.pdf
- Ruiz, E., Martínez, P.J. 2010. Analysis of an open-air swimming pool solar heating system by using an experimentally validated TRNSYS model. Solar Energy 84(1): 116-123.
- Ryan, P.J., Harleman, D.R.F., Stolzenbach, K.D. 1974. Surface heat loss from cooling ponds. Water Resources Research 10(5): 930-938.
- Sartori, E. 2000. A critical review on equations employed for the calculation of the evaporation rate from free water surfaces. Solar Energy 68(1): 77-89.
- Smith, C.C., Löf, G., Jones, R. 1994. Measurement and analysis of evaporation from an inactive outdoor swimming pool. Solar Energy 53(1): 3-7. https://doi.org/10.1016/S0038-092X(94)90597-5
- Woolley, J., Harrington, C., Modera, M. 2011. Swimming pools as heat sinks for air conditioners: Model design and experimental validation for natural thermal behavior of the pool. Building and Environment 46: 187-195. https://doi.org/10.1016/j.buildenv.2010.07.014
