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
- [x] Published the work to `android13-5.15-viennalte`; see
  [VIENNALTE_PORT_HISTORY.md](VIENNALTE_PORT_HISTORY.md) for the commit sequence.

## Build verification

- [x] Built the ARM `zImage` and registered DTBs with the Vienna defconfig.
- [x] Checked the compiled Vienna DTB for the sensor compatibles and GPIO-key
  nodes.
- [ ] Booted the kernel on a physical SM-P905 and verified the devices. Build
  success and DT inspection do not establish electrical behavior or successful
  driver probe on hardware.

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
