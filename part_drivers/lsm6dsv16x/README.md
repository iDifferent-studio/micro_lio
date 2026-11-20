# __Board Parts: LSM6DSV16X__

## __Summary__

Part LSM6DSV16X provides APIs to drive the LSM6DSV16X component through I²C, SPI or I3C.

## __Description__

### Peripherals initialization:

Part LSM6DSV16X assumes that the initialization of all needed peripherals (I2C, SPI, I3C, GPIO) is done by the main application.
After the MCU IPs have been initialized, the selected resources can be assigned to LSM6DSV16X objects. This is done in `lsm6dsv16x_io_init()`, which the user application must override.
That function is called by `lsm6dsv16x_init()`; the `.id` field of the `lsm6dsv16x_io_t` structure should be used to discriminate the resources to be assigned.

## __How to use it?__

To use the LSM6DSV16X part API, the application should define the `lsm6dsv16x_object_t` object and the `lsm6dsv16x_io_init()` function to assign hardware resources to it.
The link between the two is made by `lsm6dsv16x_init()`, which should be called after all the MCU peripherals have been initialized.

Once this is successfully done, all the other part APIs can be used freely.

## __Contributing__

STM32 customers and users who want to contribute to this component can follow instructions on the [STMicroelectronics GitHub page]( https://github.com/STMicroelectronics)

## __Keywords__
- STM32
- BSP
- Parts
- LSM6DSV16X

## __License__

Copyright (c) 2026 STMicroelectronics.

This software is licensed under terms that can be found in the LICENSE file in the root directory of this software component.
If no LICENSE file comes with this software, it is provided AS-IS.
