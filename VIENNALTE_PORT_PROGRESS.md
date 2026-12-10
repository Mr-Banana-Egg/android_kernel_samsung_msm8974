# Vienna ACK 5.15 Port Progress

**Status:** Experimental bring-up; not boot-tested on a physical SM-P905  
**Target:** Samsung Galaxy Note Pro 12.2 (SM-P905 / viennalte), Android 13 / LineageOS 20, 32-bit ARM  
**Kernel base:** Android Common Kernel `android13-5.15`  
**Updated:** 2026-12-09

This is a device-support port to ACK 5.15, not a forward port of the old Linux
3.4 kernel. The 3.4 Vienna tree is being used as a hardware reference. Keep a
working stock/3.4 boot image and recovery path available during bring-up.

## Implemented

- [x] Added and registered `qcom-msm8974-samsung-viennalte.dts`.
- [x] Added separate ACK DTB targets for the three lineage-18.1 board
  revisions: `r00`, `r10`, and `r12`. They share the currently ported ACK
  board support and retain distinct model / `qcom,msm-id` revision metadata.
- [x] Enabled the MSM8974 eDP/MDP path, including the display graph, eDP supplies,
  panel-enable and HPD GPIOs. `CONFIG_DRM_MSM_DP=y` is enabled.
- [x] Enabled the Vienna sensor I2C bus (BLSP2 QUP5 at `0xf9967000`) with pinmux
  for GPIO83/84, and added nodes for:
  - BMG160 gyroscope at `0x68`, IRQ GPIO74.
  - AK8963 magnetometer at `0x0c`, IRQ GPIO82.
  - CM3323 light sensor at `0x10`.
- [x] Enabled the BMG160 and CM3323 drivers; the AK8975 driver already supports
  the AK8963 compatible and is enabled.
- [x] Added GPIO-key nodes for Home, Volume Down, Volume Up, and the hall-flip
  input, using the legacy board GPIO assignments.
- [x] Added Vienna SDCC1/eMMC, UART console, and the existing PMIC rail settings
  to the board description.
- [x] Started the broader MSM8974 board-DTB port with an ACK-compatible
  Samsung HLTE global rev0.9 target. This is a separate Note 3 board port, not
  Vienna support.
- [x] Published the work to `android13-5.15-viennalte`; see
  [VIENNALTE_PORT_HISTORY.md](VIENNALTE_PORT_HISTORY.md) for the commit sequence.

## Build verification

- [x] Built the ARM `zImage` and registered DTBs with the Vienna defconfig,
  including the HLTE rev0.9 target.
- [x] The latest build produced 36 ARM DTBs, including eleven MSM8974 variants:
  Fairphone FP2, LG Nexus 5, Samsung klte, Samsung viennalte, and three Sony
  Xperia variants (amami, castor, honami), Vienna `r00`, `r10`, and `r12`, and
  Samsung HLTE rev0.9.
  The unrelated device DTBs are build coverage only; do not substitute them
  for a Vienna DTB.
- [x] Checked the compiled Vienna DTB for the sensor compatibles and GPIO-key
  nodes.
- [x] Checked the compiled HLTE rev0.9 DTB for board identity, MSM IDs, UART,
  key, SDHC, I2C2, and the disabled touchscreen node.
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
  `lineage-18.1`; do not copy their Linux 3.4 DTS fragments directly into ACK.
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
  However, the Vienna CPU nodes currently have no CPU OPP table or CPU supply,
  and `CONFIG_ARM_QCOM_CPUFREQ_NVMEM` is not enabled. CPU frequency scaling /
  Krait DVFS is therefore **not implemented or verified**; `CONFIG_CPU_FREQ=y`
  alone does not provide usable frequency transitions.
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
- **Display:** eDP transport is described, but the Vienna external backlight
  and EEPROM devices/drivers are not ported. Display output and brightness
  have not been tested; the eDP rail/GPIO mapping is based on legacy board
  data and is not hardware-verified.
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
- **NFC:** PN547 at `0x2b` is not bound to ACK's PN544 HCI driver; protocol
  compatibility has not been established.
- **Other sensors:** The legacy BMA255 at `0x18` has no confirmed matching
  driver in this port.
- **Connectivity and multimedia:** QCA AR6004 Wi-Fi/HSIC, WCD9320 audio,
  modem/RIL, camera, and video support are not ported.
- **Power and performance:** Krait DVFS, thermal limits, charging, and
  remaining PMIC behavior are not ported or validated.
- Android 13 userspace compatibility, BPF behavior, and graphics composition
  on this kernel/device have not been tested.

## Bring-up checklist

- [ ] Preserve a working stock/3.4 boot image and recovery path.
- [ ] Establish a safe lk2nd/fastboot and serial-console path.
- [ ] Boot on device; verify UART, eMMC, USB ADB, and ramoops if available.
- [ ] Confirm Vienna-specific GPIO, regulator, and sensor-bus wiring on hardware.
- [ ] Port and validate the panel backlight/EEPROM support; then test eDP output.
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
  power-enable GPIOs before enabling the node.
- [ ] Wacom G5SP digitizer: verify ACK driver protocol and device-specific GPIOs.
- [ ] PN547 NFC: establish driver/protocol compatibility; do not assume PN544
  compatibility.
- [ ] BMA255 accelerometer: identify a compatible ACK driver or port one.
- [ ] QCA AR6004 over HSIC, WCD9320 audio, modem/RIL, camera/video, Krait DVFS,
  thermal limits, charging, and remaining PMIC behavior.

The stock/3.4 kernel remains the fallback until these gates pass.
