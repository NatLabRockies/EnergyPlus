# Output Changes

This file documents the structural changes on the output of EnergyPlus that could affect interfaces, etc.

### Description

This will eventually become a more structured file, but currently it is not clear what format is best. As an intermediate solution, and to allow the form to be formed organically, this plain text file is being used. Entries should be clearly delimited. It is not expected that there will be but maybe a couple each release at most. Entries should also include some reference back to the repo. At least a PR number or whatever.

### Fan:SystemModel Runtime Fraction output

* Output:Variable "Fan Runtime Fraction" is now reported for every Fan:SystemModel. Previously it was only available for single-speed fans with Discrete speed control; multispeed Discrete fans reported only "Fan Runtime Fraction Speed N", and Continuous fans reported no runtime.
    * Continuous speed control: reports the fraction of the timestep the parent system assigns to fan operation (1.0 when the fan runs throughout the timestep, even at reduced airflow).
    * Multi-speed Discrete speed control: reports the overall runtime across all speeds, limited to 1.0. The existing "Fan Runtime Fraction Speed N" outputs are unchanged.
    * Single-speed Discrete speed control: unchanged, except the value is now limited to 1.0.
* Known limitations for Continuous speed control. These parents don't yet pass the fan's on-time, so the output is incomplete for them until follow-up pull requests land:
    * Unit heater, unit ventilator, window air conditioner (cycling fan), fan coil unit (cycling fan), zone evaporative cooler unit (on/off control), and desiccant dehumidifier regeneration fan with an outdoor-air inlet: report 1.0 while running instead of the cycling fraction.
    * VRF terminal unit (system curve model), cycling: reports 1.0 while running instead of the part-load ratio.
    * VRF terminal unit (fluid temperature control model), cycling draw-through fan: reports the coil part-load fraction instead of a runtime.
    * Heat pump water heater: reports 1.0 while running instead of the part-load ratio that sets evaporator airflow.

See Pull Request [#11924](https://github.com/NatLabRockies/EnergyPlus/pull/11924).
