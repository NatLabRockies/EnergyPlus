# Explicit equipment counts for refrigeration cases, walk-ins and compressor racks

Proposed by LYUml, November 2026. Related issue [#11856](https://github.com/NatLabRockies/EnergyPlus/issues/11856).

## Why the input needs to distinguish two layouts

A zone multiplier repeats the HVAC load associated with a refrigerated case. Today its electricity meters and its load on the refrigeration system account for one case. Correcting only the case meter leaves the compressor load unchanged. Applying the zone multiplier to every rack component assumes each repeated zone owns a separate rack.

The following January results come from two separately zoned display cases in the issue reproduction. Both cases have identical schedules, operate throughout the run and reject heat outdoors. The fan runs at fixed power and both racks use the same constant COP. All values are GJ.

| Physical layout | Delivered cooling | Compressor electricity | Condenser fan electricity | Refrigeration electricity |
| --- | ---: | ---: | ---: | ---: |
| Two cases on one rack | 11.156148 | 3.718716 | 0.267840 | 5.834652 |
| Two cases on two racks | 11.156148 | 3.718716 | 0.535680 | 6.102492 |

Both layouts are compatible with a representative sales zone of multiplier two. A walk-in can also adjoin several zones with different multipliers. Each surface exchanges heat with its own adjacent zone. The fan, lights and defrost heater belong to the cold room as a whole.

## Proposed input and compatibility

The optional companion object requires a name, equipment object type, equipment name and total number of identical physical units. A target may appear once. The count is a positive whole number. Input validation should reject fractional values in both IDF and native epJSON. Keeping the count in its own object preserves the positions of existing fields, including the extensible groups of walk-in surfaces.

For a case with its own rack on each of two identical floors, use the following counts.

```idf
Refrigeration:EquipmentCount, Sales cases, Refrigeration:Case, Sales display, 2;
Refrigeration:EquipmentCount, Sales racks, Refrigeration:CompressorRack, Sales rack, 2;
```

For one rack serving both cases, change the rack count to 1. Use an explicit count of 1 for a single physical object exchanging heat with a multiplied zone. Leave existing equipment definitions, including schedules, per-unit capacities and connections, in place.

The proposed opt-in applies to each named object. Omitting a count preserves that object's existing zone-credit convention. Loads delivered by a counted child still reach its parent. An existing input file needs no transition and retains its simulation results. The Input Output Reference should describe this distinction under the refrigeration objects and the Zone and ZoneGroup multipliers.

## Computation and outputs

- **Case or walk-in.** Solve the existing equations for one physical unit, including frost accumulation, drip-down and recovery of stored energy. Multiply the delivered load, defrost heat reclaim, electrical power and corresponding energies by the unit count when passing results to the system or reporting them. Use group design capacity and refrigerant inventory when assembling a parent system. For floating suction temperature, use group load divided by group design capacity.
- **Zone exchange.** For one unit exchanging signed heat $q_z$ with zone $z$, equipment reports the group exchange $Nq_z$. The representative zone and its return air receive $Nq_z/(M_z L_z)$, where $M_z$ is the Zone multiplier and $L_z$ the ZoneGroup multiplier. Apply the existing split across spaces afterwards. Zone heat-balance reports retain their representative-zone convention. Meters receive group energy once.
- **Walk-ins.** Perform this calculation separately for every adjacent zone. A closed wall without doors has zero infiltration latent load regardless of the order of the input faces. Count fans, lighting, heaters and the floor once per physical walk-in. The representative-zone approximation assumes equally exposed copies of each zone. Use explicit zones where the copies have different temperatures, schedules or exposures.
- **Rack.** Sum the loads of the attached groups once. Use the rack count for fixed installed hardware, including condenser fans, specified pump power, basin heater capacity and specified flow limits. Autocalculated quantities use the aggregate connected design capacity. A count above one represents identical racks with the same load mix, schedules and boundary conditions. Each attached case or walk-in group must divide evenly among those racks. Independently controlled or unequally loaded racks should retain separate input objects.
- **Detailed refrigeration.** A counted load can connect to a detailed system. Existing inputs continue to specify its compressors, condensers and secondary loops. Replicating an entire detailed system, its plant connections or its zone-coupled piping is outside the proposed equipment-count object. The rack option targets racks serving cases and walk-ins. Air chiller sets have a separate HVAC dispatch model.

The existing equipment output names and units remain appropriate. For counted equipment the extensive variables report group totals. COP, temperatures and dimensionless curve values retain their physical meanings.

## Prototype verification

The independent reference uses EnergyPlus develop commit `3659eb79c0` with explicitly named zones, loads and equipment. The local prototype uses the same weather and schedules and represents the repeated equipment with counts. Each monthly comparison aligns all 2,976 quarter-hour records in a month. Energy comparisons use a 0.001 J absolute tolerance plus a relative tolerance of $2\times10^{-8}$.

| Check | Independent reference |
| --- | --- |
| Shared and dedicated racks | Two explicit display cases on one rack or on separate racks. Compare delivered cooling, compressor and fan electricity, case output, zone loads and facility meters. |
| Condenser types | Air-cooled and evaporatively cooled racks, including autocalculated pump power. Constant- and variable-flow water-cooled racks on separate demand branches of one plant loop. Compare condenser heat transfer and mass flow as well as metered energy. |
| Detailed system and operating controls | Explicit cases on one detailed system. Additional rack runs exercise electric defrost, anti-sweat heaters, a nonzero return-air fraction, indoor rejection and a ZoneGroup multiplier. |
| Walk-ins crossing zone groups | Six cold rooms connecting every pair of two sales zones and three back rooms. The counted model has one walk-in definition with count six. Each sales zone sees three equivalent faces and each back room sees two. Compare each side's sensible and latent exchange, equipment energy, HVAC and facility meters. Repeat with a doorless face and reverse face order in the reference. |
| Legacy and input validation | Run the same unmodified inputs on both binaries and compare SQL values exactly. Check native epJSON with reordered keys, invalid references, duplicate counts, nonpositive or fractional counts and load groups that cannot split evenly. |

Two additional controls use the repository's secondary-loop and transcritical supermarket examples. A counted pair of half-length fish cases reproduced the full-length case on unmodified develop exactly for all nine requested energy series across 288 timesteps per example. Writing out two separate half-length cases on develop itself changed individual timestep values by up to 0.45 J. The prototype reproduced that same difference against the separate-case reference.

For the water-loop comparisons, startup produced recurring no-flow warnings confined to warmup in both the counted and explicit models. The comparisons cover the subsequent weather run. The project test suite also exercises the existing refrigeration example inputs.

## Delivery

This proposal requests review of the input and reporting conventions. Following design approval, the implementation PR would include the IDD, model and meter changes, unit coverage, user documentation and the explicit-model verification results. The existing object layouts require no transition.
