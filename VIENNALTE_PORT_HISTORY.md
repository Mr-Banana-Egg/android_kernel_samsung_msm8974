# Vienna ACK Port: Project History

This document records the decisions and work leading to the experimental
Android 13 / ACK 5.15 port for the Samsung Galaxy Note Pro 12.2
(SM-P905, `viennalte`). The current progress and actionable checklist are in
[`VIENNALTE_PORT_PROGRESS.md`](VIENNALTE_PORT_PROGRESS.md).

## Goal and approach

The original target was Android 13 (LineageOS 20) on a 32-bit ARM MSM8974
kernel. The user asked to use the Samsung MSM8974 kernel repository as a source
of Vienna drivers and board information, not to carry the old kernel forward
as the new kernel base.

The selected approach is to build on Android Common Kernel 5.15 and port only
the Vienna board/device support that can be represented by its drivers and
bindings. The Linux 3.4 Vienna tree remains a hardware reference and fallback.
Legacy device-tree properties and drivers are not assumed to be compatible
with ACK simply because they worked on the old kernel.

The project has remained experimental: no physical SM-P905 boot, serial
console, display, or Android userspace test has been performed.

## Research and planning

The initial investigation reviewed the proposed msm8974/Android 13 plan and
identified the need to keep a known-good 3.4 boot image and recovery path,
bring up the kernel in stages, and treat device-specific hardware and Android
compatibility as unverified until tested.

The repository investigation found that the existing Vienna configuration
and board data were Linux 3.4-era sources. The ACK 5.15 source had MSM8974
infrastructure and support for some relevant components, but no Vienna/P905
board DTS. The user clarified that the old tree should supply device
components and hardware knowledge while ACK supplies the new kernel base.

Important project constraints established during that research:

- The old defconfig could not be copied wholesale: many legacy symbols and
  vendor drivers do not exist in ACK 5.15.
- Vienna's eDP path requires board-specific device-tree wiring in addition
  to ACK's existing DRM MSM eDP driver.
- The legacy external eDP backlight/EEPROM devices have no completed port here;
  compiling the eDP node is not evidence that the panel will light.
- Peripheral ports must match actual device protocols, bindings, GPIOs, and
  power sequencing. Similar names or devices are not enough to establish
  compatibility.
- No device boot or hardware validation can be inferred from a successful
  kernel/DTB build.

## Branch and published changes

The work is on `android13-5.15-viennalte` in
`Mr-Banana-Egg/android_kernel_samsung_msm8974`, based on ACK
`android13-5.15`.

| Commit | Change |
| --- | --- |
| `ef3287a4b` | Started the experimental ACK 5.15 Vienna branch and added the Vienna-named ARM defconfig. |
| `8cc7b39af` | Added and registered the Vienna MSM8974 DTS, the initial eDP/MDP graph and wiring, and enabled `CONFIG_DRM_MSM_DP`. |
| `5f51f9c4d` | Added GPIO-key nodes and the QUP11 sensor bus; described BMG160, AK8963, and CM3323; enabled BMG160 and CM3323. |
| `221ed25a0` | Added the first port progress document. |
| Current work | Added ACK DTB targets for Vienna revisions r00, r10, and r12 using a shared common board description and revision metadata. |

These changes are published. The progress document is intended to be updated
as build and hardware gates are verified.

## Implemented board support

The board DTS currently describes:

- `samsung,viennalte` identity and UART console.
- SDCC1/eMMC.
- MSM8974 MDP/eDP connectivity, eDP clocks and supplies, panel-enable GPIO,
  and HPD GPIO.
- BLSP2 QUP5 sensor I2C at `0xf9967000`, with GPIO83/84 pinmux.
- BMG160 gyroscope at `0x68` (GPIO74 interrupt).
- AK8963 magnetometer at `0x0c` (GPIO82 interrupt), using ACK's AK8975 driver.
- CM3323 light sensor at `0x10`.
- Home, Volume Down, Volume Up, and hall-flip GPIO keys.
- Separate `r00`, `r10`, and `r12` DTB targets with revision-specific model and
  `qcom,msm-id` metadata, sharing the currently ported ACK board nodes.

The Vienna defconfig enables the eDP path, BMG160 and CM3323 drivers, and
AK8975/AK8963 support. The board-specific DTS is registered in the ARM DTB
build list. The legacy revision-specific charger/battery, MHL/HDMI, external
storage, camera, and other vendor hardware differences are not all ported yet;
the revision DTBs must not be interpreted as complete ports of those old
3.4-era configurations.

Some electrical details are carried over from the legacy board data and remain
inferences until measured on the device. In particular, the eDP rail and GPIO
assignments and the sensor interrupt wiring have not been tested on hardware.

## Build and verification history

The build environment was prepared with Clang/LLD 14, ARM GNU cross tools,
DTC, and kernel host dependencies. This source/build setup needs explicit
versioned LLVM utility names because unversioned commands such as `ld.lld`,
`llvm-ar`, or `llvm-objdump` are not necessarily installed.

Using the Vienna defconfig, the ARM `zImage` and registered DTBs built
successfully. The compiled Vienna DTB was inspected to confirm that its
sensor compatible strings and GPIO-key nodes are present. The BMG160, CM3323,
and AK8975 driver options were confirmed enabled in the generated config.

The initial build produced 32 ARM DTBs, including seven MSM8974 device
variants. After adding Vienna r00/r10/r12, the build produced 35 ARM DTBs and
ten MSM8974 variants. All four Vienna DTBs (generic plus r00/r10/r12) compiled
and their model/compatible/revision metadata was inspected. Other board DTBs
show only that their descriptions compile; they are not interchangeable with
Vienna's DTBs and do not imply those devices were tested.

This proves only that the selected kernel sources compile and that the DTB
contains the described nodes. It does not prove that the devices respond,
that the wiring and regulator assumptions are correct, or that the kernel
boots on the tablet.

## CPU, idle, and thermal status

The shared MSM8974 DTS describes four Krait CPU nodes, CPU ACC/SAW links, the
Krait PMU, and a CPU idle state. The defconfig enables `CONFIG_CPU_FREQ`,
`CONFIG_CPUFREQ_DT`, and `CONFIG_CPU_IDLE`. These generic options and SoC
descriptions do not amount to working Krait frequency scaling: the CPU nodes
currently have no OPP table or CPU supply, and `CONFIG_ARM_QCOM_CPUFREQ_NVMEM`
is not enabled. The Krait DVFS path, safe operating points, voltage control,
and clock sequencing remain to be investigated and validated.

`CONFIG_THERMAL` and `CONFIG_QCOM_TSENS` are enabled, and the SoC DTS describes
TSENS plus thermal zones/trips. CPU cooling-map linkage and the resulting
hardware throttling behavior have not been verified. CPU idle and thermal
operation likewise have not been tested on the tablet.

## Not yet ported or verified

- Safe lk2nd/fastboot procedure and real-device kernel boot.
- UART console, eMMC, USB ADB, ramoops, Android init, and `netd`.
- eDP panel operation, backlight control, and external EEPROM devices.
- Krait CPU frequency scaling/DVFS, CPU idle behavior, and thermal throttling.
- Atmel maXTouch at `0x4a`: ACK supports a modern maXTouch binding, but the
  legacy board needs two power-enable GPIOs and device-specific setup that
  have not been represented.
- Wacom G5SP at `0x56`: ACK has a Wacom I2C driver, but compatibility with the
  Vienna device protocol and controls remains unknown.
- PN547 NFC at `0x2b`: compatibility with ACK's PN544 driver/protocol is
  unconfirmed.
- BMA255 accelerometer at `0x18`: no compatible driver has been established.
- QCA AR6004 Wi-Fi over HSIC, WCD9320 audio, modem/RIL, camera/video, Krait
  DVFS, thermal limits, charging, and other PMIC behavior.
- Android 13 BPF/userspace behavior, SurfaceFlinger composition, and GLES.

Do not mark an item complete solely because it compiles. Update the checklist
in `VIENNALTE_PORT_PROGRESS.md` only after the relevant evidence exists, and
distinguish source/build validation from physical-device validation.
