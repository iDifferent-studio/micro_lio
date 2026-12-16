# Micro LIO

![Micro LIO overall scale](doc_asset/overall_scale.jpg)

Micro LIO is a compact LiDAR-IMU combo sensor module that combines depth
measurements with inertial data for host-side applications such as mapping
and localization.

## Key Features

- STM32C552KEU6 microcontroller, VL53L9 time-of-flight (ToF) sensor, and LSM6DSV16X IMU.
- Four-layer PCB with single-sided SMT assembly for low manufacturing cost.
- USB CDC streaming of IMU data and either ToF point clouds or raw ToF frames.
- On-device point-cloud generation from raw ToF frames.
- IMU acceleration, angular velocity, and quaternion output.
- ToF triggering synchronized to IMU DRDY timing.
- USB command to enter the STM32 system DFU bootloader.

| Front | Back |
| --- | --- |
| ![Micro LIO hardware front](doc_asset/hardware_front.jpg) | ![Micro LIO hardware back](doc_asset/hardware_back.jpg) |

## Mechanical Specs

The board dimensions and mounting-hole positions are compatible with Raspberry
Pi Camera Modules 1, 2, and 3.

## Demo

![FAST-LIO demo](doc_asset/fast_lio_demo.gif)

This ROS 2 demo uses FAST-LIO to estimate 6-DoF odometry from point-cloud and
IMU data. ROS2 driver and FAST_LIO config file: [ROS 2 driver repository](https://github.com/iDifferent-studio/micro_lio_ros2_driver).

## Online pointcloud preview and DFU tool

![FAST-LIO demo](doc_asset/micro_lio_studio.png)

URL：[micro_lio studio](https://idifferent-studio.github.io/micro_lio/micro_lio_studio_web.html).

This browser-based tool visualizes live 3D point clouds and IMU attitude, and
provides controls for USB serial communication and STM32 firmware flashing via
WebUSB DFU. Hardware access requires a browser that supports WebSerial and
WebUSB.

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
│   ├── Design_File/               Altium project, schematic, step 3D model and PCB design
│   └── fabrication_file/          Gerber, drill, BOM, and placement files
└── doc_asset/                     Documentation images and demo animation
```

## Commands and Configuration Registers

Protocol v2 uses microsecond timestamps. Host-to-device messages use the
following format; multibyte fields are little-endian:

| Offset | Field | Type | Description |
| ---: | --- | --- | --- |
| 0 | Magic | 4 bytes | ASCII `MLIO` |
| 4 | Version | `uint8` | `0x02` |
| 5 | Address | `uint8` | Register address or command |
| 6 | Argument | `uint8` | Present only when address is below `0xA0` |
| 6 or 7 | CRC | `uint32` | CRC-32/ISO-HDLC over all preceding bytes; offset 6 for commands, 7 for register operations |

Register operations are 11 bytes and commands at `0xA0` and above are 10
bytes. Messages can be fragmented or combined in USB reads.

The CRC column shows the four transmitted bytes, least significant byte first.
Each complete message consists of `4D 4C 49 4F 02`, then the address and
argument below (if present), followed by those CRC bytes.

| Address | Argument | Purpose | CRC bytes |
| --- | --- | --- | --- |
| `0x82` | `0x00` / `0x01` | Set point-cloud mode (default) / raw mode | `24 5D 8F 5C` / `B2 6D 88 2B` |
| `0x83` | `0x00` | Read IMU-to-ToF extrinsics | `65 6C 94 45` |
| `0x83` | `0x01` | Read the 2,332-byte VL53L9 calibration data | `F3 5C 93 32` |
| `0xA0` | None | Start IMU and ToF output | `79 11 3D E6` |
| `0xA1` | None | Stop output and discard queued samples | `EF 21 3A 91` |
| `0xAF` | None | Request the system USB DFU bootloader | `E8 0C 82 76` |

Output is stopped initially. The LED indicates the output state:

| Output state | LED |
| --- | --- |
| Stopped | On continuously |
| Point-cloud mode | Toggles every 500 ms |
| Raw mode | Toggles every 250 ms |

An already active USB packet finishes before the stop response.
Each valid command receives a type 4 response. Commands with an invalid CRC
are discarded without a response; hosts should use a timeout. The DFU
response acknowledges the request, not successful entry into the bootloader.

## Output Data Format

Device-to-host output is a USB CDC byte stream. All multibyte fields are
little-endian. Every packet has a 24-byte header:

| Offset | Field | Type | Description |
| ---: | --- | --- | --- |
| 0 | Magic | 4 bytes | ASCII `MLIO` |
| 4 | Version | `uint8` | `2` |
| 5 | Type | `uint8` | `1`: IMU, `2`: raw ToF, `3`: point cloud, `4`: command response |
| 6 | Payload length | `uint16` | Payload bytes, excluding the CRC trailer |
| 8 | Sequence | `uint32` | Separate IMU and shared ToF counters |
| 12 | Timestamp | `uint32` | TIM2 counter in microseconds |
| 16 | IMU drops | `uint32` | Cumulative IMU packet drops |
| 20 | ToF drops | `uint32` | Cumulative ToF frame drops |

Each packet ends in a little-endian `uint32` CRC covering the 24-byte header
and payload. Both directions use CRC-32/ISO-HDLC: polynomial `0x04C11DB7`,
initial value `0xFFFFFFFF`, reflected input and output, final XOR
`0xFFFFFFFF`; the check value for `123456789` is `0xCBF43926`. Receivers
should validate the type, payload length and CRC when resynchronizing and use
sequence numbers to detect missing packets. Timestamps, sequence numbers, and
drop counters wrap modulo 2^32.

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

### Type 4: Command Response

Offsets are relative to the payload, after the 24-byte packet header.

| Offset | Field | Type | Description |
| ---: | --- | --- | --- |
| 0 | Address | `uint8` | Address of the command or register operation |
| 1 | Status | `uint8` | `0`: accepted; `1`: unsupported address or argument |
| 2 | Argument | `uint8` | Echoed argument; zero placeholder for commands at `0xA0` and above |
| 3 | Extrinsics or calibration data | 24 or 2,332 bytes | Present only for a successful `0x83` response: argument `0x00` returns extrinsics; `0x01` returns calibration |

For `0x83 0x00`, the extrinsics are little-endian IEEE-754 float32 values:

| Payload offset | Field | Unit | Value |
| --- | --- | --- | --- |
| 3 | Translation X | m | -0.004216 |
| 7 | Translation Y | m | 0.005643 |
| 11 | Translation Z | m | -0.002885 |
| 15 | Roll | rad | 0 |
| 19 | Pitch | rad | 0 |
| 23 | Yaw | rad | 0 |

They describe the output IMU frame relative to the ToF RX optical-axis frame:
translation is the IMU origin expressed in the ToF frame, and rotation maps
IMU-frame vectors to the ToF frame as `Rz(yaw) * Ry(pitch) * Rx(roll)`.
The values assume the output IMU axes are aligned with the ToF axes after
firmware rotation.
These are read-only metadata and are not applied to IMU data or point clouds.

Extrinsics responses have a 27-byte payload (55 bytes including header and
CRC); calibration responses have a 2,335-byte payload. Other responses have a
three-byte payload. Response sequence and timestamp are zero; they are not
sensor timestamps.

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

> [!TIP]
> For firmware using the legacy protocol (before v2), send the five bytes
> `4D 4C 49 4F AF` over USB CDC to request DFU. This command has no version
> byte or CRC and is not compatible with protocol v2.

## License

See [LICENSE.md](LICENSE.md) for an overview of the repository's licenses.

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
