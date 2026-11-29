---
pagetitle: Release Notes for LSM6DSV16X part driver
lang: en
---

::: {.row}
::: {.col-sm-12 .col-lg-4}

<center>
# Release Notes for <mark>lsm6dsv16x_part_drivers</mark>
</center>

# Purpose

The part driver is the interface for an external device on the board. It does not directly depend on the HAL nor on the board hardware design. This driver provides specific unitary services and could be used by any board integrating this external component.

The principle of the STM32Cube part drivers' architecture is intended to:

- Make the parts drivers easily used directly by applicative code
with better glue logic between components and bus.
- Separate the driver core from resources configuration and definition.
- Have direct services call from application level without using driver and class data structures.

:::

::: {.col-sm-12 .col-lg-8}
# Update history

::: {.collapse}
<input type="checkbox" id="collapse-v-1-1-0" aria-hidden="true">
<label for="collapse-v-1-1-0" aria-hidden="true">**1.1.0 / 10-July-2026**</label>
<div>


## Main changes

### Maintenance release

Update PID driver and add I3C support.

## Known limitations

No limitation raised for this part driver.

## Dependencies

Configuration and code generation features require STM32CubeMX2 >= 1.0.0.

</div>
:::

:::
:::

<footer class="sticky">
For complete documentation on STM32 Microcontrollers </mark> ,
visit: [[www.st.com/stm32](http://www.st.com/stm32)]{style="font-color: blue;"}

This release note uses up to date web standards and, for this reason, should not
be opened with Internet Explorer but preferably with popular browsers such as
Google Chrome, Mozilla Firefox, Opera or Microsoft Edge.
</footer>
