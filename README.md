# Micro LIO

![Micro LIO overall scale](doc_asset/overall_scale.jpg)

Micro LIO is a compact LiDAR-IMU combo sensor module that combines depth
measurements with inertial data for host-side applications such as mapping
and localization. It uses an STM32C552KEU6 microcontroller, a VL53L9
time-of-flight (ToF) sensor, and an LSM6DSV16X IMU. The firmware streams IMU
samples and either ToF point clouds or raw ToF frames over USB CDC. The ToF
sensor is triggered from the IMU data-ready timing.

The point cloud is generated on the MCU from the sensor's raw frames. The IMU
output includes acceleration, angular velocity, and an SFLP game-rotation
quaternion. The firmware also accepts a USB command to enter the STM32 system
DFU bootloader.

| Front | Back |
| --- | --- |
| ![Micro LIO hardware front](doc_asset/hardware_front.jpg) | ![Micro LIO hardware back](doc_asset/hardware_back.jpg) |

## Repository Structure

```text
micro_lio/
├── micro_lio_fw/                  STM32 firmware and bundled dependencies
│   ├── main.c                     Sensor setup, synchronization, and processing
│   ├── usb_stream.c, usb_stream.h USB streaming and control protocol
│   ├── raw2pcd.c, raw2pcd.h       Raw-frame to point-cloud conversion
│   ├── cmake/                     Toolchain and generated build settings
│   ├── generated/                 Generated peripheral configuration
│   ├── middleware/                USBX and ToF conversion middleware
│   ├── part_drivers/              Sensor drivers
│   └── utilities/                 Sensor and system utilities
├── micro_lio_hw/
│   ├── Design_File/               Altium project, schematic, and PCB design
│   └── fabrication_file/          Gerber, drill, BOM, and placement files
└── doc_asset/                     Documentation images
```

## Commands and Configuration Registers

Host-to-device control messages are binary, not ASCII commands. Each message
begins with the four-byte magic `MLIO` (`4D 4C 49 4F`), followed by a one-byte
address. The data length depends on the address.

| Address | Purpose | Data | Example bytes |
| --- | --- | --- | --- |
| `0x82` | ToF output mode register | `0x00`: point cloud (default); `0x01`: raw frame | `4D 4C 49 4F 82 00` or `4D 4C 49 4F 82 01` |
| `0xAF` | Enter system USB DFU | None | `4D 4C 49 4F AF` |

Addresses `0xA0` through `0xFF` are reserved for commands; only `0xAF` is
currently implemented. Unsupported addresses or values set a firmware-side
error and do not change the mode. There is no acknowledgment or readback, so a
successful host write does not confirm that the device accepted the command.

Commands may be split across USB reads. An incomplete `0x82` write waits for
its value; a subsequent byte, even the start of another command, will be
consumed as that value. Reconnecting resets the parser. Earlier single-byte
mode and DFU commands are not compatible with this format.

## Output Data Format

Device-to-host output is a USB CDC byte stream. All multibyte fields are
little-endian. Every packet has a 24-byte header:

| Offset | Field | Type | Description |
| ---: | --- | --- | --- |
| 0 | Magic | 4 bytes | ASCII `MLIO` |
| 4 | Version | `uint8` | `1` |
| 5 | Type | `uint8` | `1`: IMU, `2`: raw ToF, `3`: point cloud |
| 6 | Payload length | `uint16` | Bytes after the header |
| 8 | Sequence | `uint32` | Separate IMU and shared ToF counters |
| 12 | Timestamp | `uint32` | MCU tick in milliseconds |
| 16 | IMU drops | `uint32` | Cumulative IMU packet drops |
| 20 | ToF drops | `uint32` | Cumulative ToF frame drops |

There is no CRC. Receivers should validate the type and payload length when
resynchronizing and use sequence numbers to detect missing packets. Timestamps,
sequence numbers, and drop counters wrap modulo 2^32.

### Type 1: IMU

The IMU payload is 28 bytes. Offsets below are relative to the payload, after
the 24-byte packet header.

| Offset | Field | Type | Unit / scale | Description |
| ---: | --- | --- | --- | --- |
| 0 | `acc_x`, `acc_y`, `acc_z` | `int16` x 3 | Raw counts; 0.061 mg/LSB | Acceleration, full scale +/-2 g |
| 6 | `gyro_x`, `gyro_y`, `gyro_z` | `int16` x 3 | Raw counts; 70 mdps/LSB | Angular velocity, full scale +/-2000 degrees/s |
| 12 | Quaternion `x`, `y`, `z`, `w` | IEEE-754 `float32` x 4 | Dimensionless | SFLP game rotation |

Multiply acceleration counts by 0.061 to obtain milligravity (mg), and gyro
counts by 70 to obtain millidegrees per second (mdps). These scales correspond
to the current full-scale settings.

### Type 2: Raw ToF

The payload is a complete 14,842-byte VL53L9 raw frame for the configured
54 x 42 output.

### Type 3: Point Cloud

The payload contains 54 x 42 points in row-major order, totaling 18,144 bytes.
Each point occupies eight bytes; offsets below are relative to the start of
each point:

| Offset | Field | Type | Unit |
| ---: | --- | --- | --- |
| 0 | `x` | `int16` | mm |
| 2 | `y` | `int16` | mm |
| 4 | `z` | `uint16` | mm; zero marks an invalid point |
| 6 | amplitude | `uint16` | Raw sensor amplitude |

## Output Performance

| Output | Configured rate | Availability |
| --- | --- | --- |
| IMU FIFO batching and SFLP | 120 Hz | Both ToF modes |
| Raw ToF frames | Up to 30 frames/s | Raw mode |
| ToF point clouds | Up to 15 frames/s | Point-cloud mode |

These are configured rates, not guaranteed measured throughput. Processing,
USB bandwidth, host consumption, and sensor timing can reduce delivered rates.
Busy or disconnected USB can cause packet drops, and trigger opportunities
skipped while ToF processing is busy are not included in the drop counters.

## Firmware Build and Flashing

### Build

The included CMake preset targets STM32C552KEU6 using the Arm GNU toolchain.
Install CMake 3.30 or later, Ninja, and Arm GNU Toolchain 14.3.1 (including
`arm-none-eabi-gcc` and `arm-none-eabi-g++`), and add them to `PATH`.
STM32CubeIDE's bundled tools can also be used.

From `micro_lio_fw/`:

```sh
cmake --preset debug_GCC_STM32C552KEU6
cmake --build --preset debug_GCC_STM32C552KEU6
```

The debug firmware is written to
`micro_lio_fw/build/debug_GCC_STM32C552KEU6/micro_lio.elf`.

### Flash

**USB DFU is the recommended method.** A new MCU can enter its system USB
bootloader by default.

1. Connect the board by USB. If the application firmware
is already running, send the DFU command described above to put the MCU in DFU mode.
2. In STM32CubeProgrammer, select the USB interface and connect to the device.
3. Open the generated `micro_lio.elf`, download it, and verify it.
4. Power cycle the device(unplug and plug the USB cable) to start the application.

Alternatively, connect an ST-LINK to the SWD test points on the back of the
board. Select the ST-LINK interface in STM32CubeProgrammer, connect to the
device, and download and verify the ELF. Reset or power-cycle the board
afterward as needed.

## License

The project's original hardware design and fabrication files are licensed
under CC BY-NC 4.0, subject to third-party rights. The PCB includes graphics
with their own terms, including a CC BY-SA 4.0 symbol. See the
[hardware license and third-party notices](micro_lio_hw/LICENSE-HARDWARE.md) for the
license scope and attribution. Commercial use of the original hardware
materials requires separate permission from the rights holder.

Original firmware contributions by iDifferent Studio are licensed under the
[MIT License](micro_lio_fw/LICENSE-FIRMWARE.md), subject to third-party rights. The MIT
license permits commercial use of those contributions; it does not apply to
the hardware or replace the terms of third-party or generated components.
Bundled components have their own copyright notices and license terms; consult
their accompanying license files before use or redistribution. For example, the
[raw2pcd middleware license](micro_lio_fw/middleware/raw2pcd/LICENSE.txt)
contains ST-specific conditions, and other dependencies have separate terms.
