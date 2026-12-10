# Vienna ACK 5.15 Port Progress

**Status:** Experimental bring-up; not boot-tested on a physical SM-P905  
**Target:** Samsung Galaxy Note Pro 12.2 (SM-P905 / viennalte), Android 13 / LineageOS 20, 32-bit ARM  
**Kernel base:** Android Common Kernel `android13-5.15`  
**Updated:** 2026-12-10

This is a device-support port to ACK 5.15, not a forward port of the old Linux
3.4 kernel. The `lineage-18.1` Vienna branch is being used as a hardware and
driver reference. Keep a working stock/3.4 boot image and recovery path
available during bring-up.

## Implemented

- [x] Added and registered `qcom-msm8974-samsung-viennalte.dts`.
- [x] Added separate ACK DTB targets for the three lineage-18.1 board
  revisions: `r00`, `r10`, and `r12`. They share the currently ported ACK
  board support and retain distinct model / `qcom,msm-id` revision metadata.
- [x] Enabled the MSM8974 eDP/MDP path, including the display graph, eDP supplies,
  panel-enable and HPD GPIOs. `CONFIG_DRM_MSM_DP=y` is enabled.
- [x] Configured ACK's PM8941 WLED backlight driver using the legacy Vienna
  string count, current limits, OVP, switching frequency, and boot-off state.
- [x] Added the GPIO-I2C eDP backlight controller at `0x2c`, using the legacy
  register sequence and enable GPIO69. The ACK eDP controller now enables it
  only after successful link training and disables it on shutdown. The PM8941
  WLED remains the brightness-control path; Android's selection between the
  binary controller and WLED backlight devices is untested. The separate
  EEPROM/TCON device at `0x30` remains unported.
- [x] Enabled the Vienna sensor I2C bus (BLSP2 QUP5 at `0xf9967000`) with pinmux
  for GPIO83/84, and added nodes for:
  - BMG160 gyroscope at `0x68`, IRQ GPIO74.
  - AK8963 magnetometer at `0x0c`, IRQ GPIO82.
  - CM3323 light sensor at `0x10`.
- [x] Enabled the BMG160 and CM3323 drivers; the AK8975 driver already supports
  the AK8963 compatible and is enabled.
- [x] Added the BMA255 at I2C address `0x18` using ACK's native BMC150 IIO
  driver, with the legacy INT1/INT2 GPIOs (86/49) and L18/LVS1 supplies from
  the `lineage-18.1` Vienna DTS. The legacy `chip_pos = 7` axis remap is
  represented by an ACK `mount-matrix`.
- [x] Ported the PN547 `/dev/pn547` character-device interface to ACK 5.15,
  including its power/firmware modes and read-cancel ioctl. Added the missing
  BLSP10 I2C controller, Vienna pinmux, GPIO wiring, and a DT binding.
- [x] Added GPIO-key nodes for Home, Volume Down, Volume Up, and the hall-flip
  input, using the legacy board GPIO assignments.
- [x] Added Vienna SDCC1/eMMC, UART console, and the existing PMIC rail settings
  to the board description.
- [x] Started the broader MSM8974 board-DTB port with an ACK-compatible
  Samsung HLTE global rev0.9 target. This is a separate Note 3 board port, not
  Vienna support.
- [x] Added an ACK-compatible Samsung HLTE rev0.6 DTB target, sharing the
  currently ported rev0.9 board-support subset while retaining rev0.6 identity
  and all three legacy MSM-ID revisions. Revision-specific legacy peripherals
  remain unported.
- [x] Published the work to `android13-5.15-viennalte`; see
  [VIENNALTE_PORT_HISTORY.md](VIENNALTE_PORT_HISTORY.md) for the commit sequence.

## Build verification

- [x] Built the ARM `zImage` and registered DTBs with the Vienna defconfig,
  including the HLTE rev0.9 target.
- [x] Built the ARM `zImage` with the PN547 character-device driver enabled and
  rebuilt the generic Vienna DTB plus the `r00`, `r10`, and `r12` variants with
  the new BLSP10/NFC description.
- [x] Rebuilt all registered ARM DTBs after adding the native BMA255 node; the
  generic Vienna DTB and `r00`, `r10`, and `r12` variants compile.
- [x] A previous full build produced 36 ARM DTBs, including eleven MSM8974 variants:
  Fairphone FP2, LG Nexus 5, Samsung klte, Samsung viennalte, and three Sony
  Xperia variants (amami, castor, honami), Vienna `r00`, `r10`, and `r12`, and
  Samsung HLTE rev0.9.
  The unrelated device DTBs are build coverage only; do not substitute them
  for a Vienna DTB.
- [x] Checked the compiled Vienna DTB for the sensor compatibles and GPIO-key
  nodes.
- [x] Checked the compiled Vienna DTB for the PN547 node, address, interrupt,
  GPIO assignments, and active-high levels.
- [x] Built the Vienna DTB with the PM8941 WLED node enabled and inspected its
  translated limits, three strings, and zero default brightness.
- [x] Built the Vienna ARM kernel and all registered DTBs with the GPIO-I2C
  backlight controller and eDP link-training integration enabled.
- [x] Inspected the compiled Vienna DTB for the GPIO-I2C bus, controller
  address, enable GPIO, and eDP backlight reference.
- [x] Checked the compiled HLTE rev0.9 DTB for board identity, MSM IDs, UART,
  key, SDHC, I2C2, and the disabled touchscreen node.
- [x] Built the HLTE rev0.6 and rev0.9 DTBs and inspected the rev0.6 board
  identity, all three MSM IDs, UART/storage aliases, and disabled touchscreen.
  Compilation and DT inspection do not establish physical-device behavior.
- [ ] Booted the kernel on a physical SM-P905 and verified the devices. Build
  success and DT inspection do not establish electrical behavior or successful
  driver probe on hardware.

## MSM8974 board-DTB expansion

- [x] Ported and built the first ACK-compatible Samsung HLTE target:
  `qcom-msm8974-samsung-hlte-r09.dtb`. It currently describes board identity,
  UART, PM8941 GPIO keys, eMMC, removable storage, and the corresponding PMIC
  rails.
- [x] Added the HLTE I2C2 bus and a Synaptics RMI4 touchscreen description from
  the legacy board data. The touchscreen node is intentionally disabled:
  legacy data identifies a 1.8 V L10 rail and GPIO-controlled external LDO,
  while the ACK RMI4 driver requires both VDD and VIO supplies. Do not enable
  the node until its power wiring and RMI function layout are confirmed.
- [ ] Port the remaining HLTE revisions and regional variants from
  `lineage-18.1`; rev0.6 and rev0.9 currently share only the basic ACK board
  support subset, and revision-specific peripherals remain unported. Do not
  copy their Linux 3.4 DTS fragments directly into ACK.
- [ ] Port the other Samsung MSM8974 board DTBs in buildable ACK-compatible
  batches, translating device bindings and dependencies as needed.
- [ ] Keep a per-board/revision inventory and distinguish compiled DTBs from
  hardware-verified support. The legacy source tree contains substantially
  more board revisions than this initial HLTE target.

### HLTE component backlog

- [ ] Resolve the touchscreen external-LDO and VIO requirements; add the
  correct RMI function nodes before enabling the touchscreen.
- [ ] Port the HLTE display/panel only after an ACK-compatible panel driver
  and its power/reset sequence are identified.
- [ ] Investigate Wacom, NFC, sensor-hub, audio, charger, and camera/video
  support individually; legacy-only drivers and properties are not enabled
  just because they appear in the old device tree.

## CPU and thermal status

- The MSM8974 SoC DTS describes four Krait CPUs, their ACC/SAW links, a Krait
  PMU, and an idle state. These are SoC-level descriptions, not evidence that
  Vienna's performance or idle behavior has been tested.
- The defconfig enables the CPUFreq core, generic DT CPUFreq, and CPU idle.
  The Qualcomm CPUFreq NVMEM driver has an MSM8974 match, but the Vienna CPU
  nodes currently have no CPU OPP table or CPU supply and
  `CONFIG_ARM_QCOM_CPUFREQ_NVMEM` is not enabled. CPU frequency scaling / Krait
  DVFS is therefore **not implemented or verified**; `CONFIG_CPU_FREQ=y` alone
  does not provide usable frequency transitions.
- Thermal support and QCOM TSENS are enabled, and the SoC DTS describes
  thermal sensors/zones and trips. CPU cooling / frequency-throttling linkage
  and actual thermal response remain unverified.

Example build using a versioned LLVM toolchain:

```sh
make O=out-vienna ARCH=arm CC=clang-14 HOSTCC=clang-14 lineage_viennalteeur_defconfig
make O=out-vienna ARCH=arm CC=clang-14 HOSTCC=clang-14 \
  LD=ld.lld-14 HOSTLD=ld.lld-14 AR=llvm-ar-14 NM=llvm-nm-14 \
  OBJCOPY=llvm-objcopy-14 OBJDUMP=llvm-objdump-14 STRIP=llvm-strip-14 \
  READELF=llvm-readelf-14 LLVM=1 CROSS_COMPILE=arm-linux-gnueabi- \
  -j8 zImage dtbs
```

Expected outputs:

- `out-vienna/arch/arm/boot/zImage`
- `out-vienna/arch/arm/boot/dts/qcom-msm8974-samsung-viennalte.dtb`

## Not yet ported or verified

- **Boot and console:** No real-device boot, UART, eMMC, USB ADB, ramoops, or
  lk2nd validation has been performed.
- **Display:** eDP transport, PM8941 WLED brightness control, and the GPIO-I2C
  backlight controller at `0x2c` are now described; the controller is activated
  after successful eDP link training. The EEPROM/TCON device at `0x30` and its
  restore/tuning sequence remain unported. Display output, actual brightness,
  and Android's choice of backlight device have not been tested.
- **Revision-specific legacy hardware:** The three ACK DTB targets currently
  share the ported board nodes. Differences in the old revisions for MHL/HDMI,
  charger and battery controllers, external storage, camera, and other vendor
  devices have not all been translated to ACK bindings/drivers. The `qcom,msm-id`
  metadata is preserved, but bootloader selection of these variants is untested.
- **Touchscreen:** The legacy maXTouch device is at `0x4a`, but its two
  touchscreen power-enable GPIOs and device-specific setup are not represented
  by the current ACK binding.
- **Wacom:** The G5SP digitizer at `0x56` uses legacy-specific controls; ACK's
  Wacom driver compatibility with this device is unconfirmed.
- **NFC:** A PN547 `/dev/pn547` driver and the BLSP10 (`0xf9966000`) controller
  and Vienna wiring are now ported. The device uses address `0x2b`, IRQ GPIO59,
  VEN PM8941 GPIO13, and firmware GPIO63. The legacy driver writes VEN as raw
  high/low levels despite its active-low DT flag; the ACK binding models those
  levels as active-high to preserve the legacy sequence. Android HAL operation,
  actual GPIO polarity, and physical-device behavior remain unverified; the
  separate NXP NCI driver is not used because its Kconfig warns about
  incompatibility with NXP libnfc.
- **Other sensors:** The BMA255 now uses ACK's BMC150 IIO driver and its legacy
  `chip_pos` rotation is represented in the DT, but physical sensor behavior
  remains unverified.
- **Connectivity and multimedia:** The legacy tree describes QCA AR6004 over
  HSIC; ACK has ath6kl USB/SDIO support, but the Vienna transport, firmware,
  and board data are not verified. ACK has no WCD9320 codec driver matching the
  legacy Taiko SLIMbus card. Modem/RIL, camera, and video support are not ported.
- **Power and performance:** Krait DVFS, thermal limits, charging, and
  remaining PMIC behavior are not ported or validated.
- Android 13 userspace compatibility, BPF behavior, and graphics composition
  on this kernel/device have not been tested.

## Bring-up checklist

- [ ] Preserve a working stock/3.4 boot image and recovery path.
- [ ] Establish a safe lk2nd/fastboot and serial-console path.
- [ ] Boot on device; verify UART, eMMC, USB ADB, and ramoops if available.
- [x] Translate the source-known BMA255 bus, rails, IRQs, and axis orientation
  into the ACK board description using the `lineage-18.1` reference.
- [x] Port the PN547 vendor misc-device ABI and BLSP10 wiring to ACK 5.15.
- [ ] Confirm Vienna-specific GPIO, regulator, and sensor-bus wiring on hardware.
- [x] Port the GPIO-I2C backlight controller and activate it after eDP link
  training. The binary controller and PM8941 WLED expose separate backlight
  devices; their Android userspace interaction remains unverified.
- [ ] Port the EEPROM/TCON restore and tuning support at I2C address `0x30`.
- [ ] Test eDP output and brightness on a physical SM-P905.
- [ ] Verify Android init and `netd` with this kernel configuration.
- [ ] Test SurfaceFlinger composition; start with software GLES if needed.
- [ ] Investigate and implement safe Krait DVFS: validate the ACK cpufreq/NVMEM
  path, CPU OPP/bin data, voltage rails, and clock/ACC/SAW sequencing before
  enabling frequency transitions.
- [ ] Validate CPU idle, TSENS readings, and thermal throttling on hardware.
- [ ] Port additional peripherals only after ACK bindings, power sequencing,
  and protocols are confirmed.
- [ ] Record physical test results and update this checklist as each gate passes.

## Peripheral backlog

- [ ] maXTouch touchscreen: translate the binding and account for both legacy
  power-enable GPIOs before enabling the node. The LineageOS 18.1 reference
  identifies address `0x4a`, IRQ PM8941 GPIO30, reset GPIO9, power-enable
  GPIOs10/23, and L10. Its legacy driver enables GPIO23, waits 1 ms, enables
  GPIO10, waits 30 ms, then releases reset and waits 100 ms. ACK's binding
  does not describe this sequence directly, and the mapping of those switches
  to the driver's supply rails is not established; keep the node unbound until
  both are modeled without carrying over the legacy driver.
- [ ] Wacom G5SP digitizer: the LineageOS 18.1 reference identifies address
  `0x56` on BLSP6, IRQ GPIO144, enable PMIC GPIO35, firmware GPIO44, PDCT GPIO145,
  and sense PMIC GPIO20. ACK's generic Wacom I2C driver has not been shown to
  support this device's protocol and controls.
- [x] PN547 NFC: ported a dedicated `/dev/pn547` driver preserving the legacy
  power modes and read-cancel ioctl, and added BLSP10 plus Vienna's address,
  interrupt, VEN, and firmware GPIO wiring. VEN is represented active-high to
  match the legacy driver's raw GPIO toggles, not its old active-low flag.
  Android HAL and physical-device operation remain unverified.
- [x] BMA255 accelerometer: use ACK's BMC150 IIO driver with the legacy sensor
  bus, interrupt, supply, and `chip_pos = 7` orientation data. Source
  integration does not verify sensor operation or axis orientation on hardware.
- [ ] QCA AR6004 over HSIC, WCD9320 Taiko audio, modem/RIL, camera/video, Krait
  DVFS, thermal limits, charging, and remaining PMIC behavior. ACK's available
  ath6kl and codec support do not establish Vienna's transport, firmware, codec
  wiring, or machine-card compatibility.

The stock/3.4 kernel remains the fallback until these gates pass.
