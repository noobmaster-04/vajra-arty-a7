# VAJRA on the Arty A7-100T

**DREAM Community · SoC Engineering**

Run a 50 MHz SHAKTI C-Class RV64 processor on the Digilent Arty A7-100T. The default image boots from 8 KiB of FPGA block RAM and opens an interactive diagnostic console over the board’s USB connection. You can check the timer, temperature sensor and pushbutton without external hardware.

[GitHub repository](https://github.com/noobmaster-04/vajra-arty-a7) · [Installation and verification manual](docs/VAJRA-Manual.pdf) · [Build manifest](manifest.json) · [Board files](fpga/arty-a7-100t) · [Diagnostic firmware](firmware)

## System architecture

[Architectural changes and implementation analysis](docs/VAJRA-Architecture.pdf)


![VAJRA system console with the RV64 core, debug interface, AXI4 memory path and AXI4-Lite peripherals](docs/architecture.png)

The CPU and debug module share the AXI4 fabric. DDR3 traffic passes through the clock converter to the MIG controller. A separate bridge connects the core to boot RAM and the peripheral registers. Ethernet is shown for completeness and was excluded from the board tests.

## Hardware releases

Download prebuilt FPGA bitstreams, firmware, implementation reports and SHA-256 checksums from [GitHub Releases](https://github.com/noobmaster-04/vajra-arty-a7/releases).

## Choose a profile

| Profile | Purpose | Manual |
| --- | --- | --- |
| `system_console` | UART0 console, interrupts, GPIO, PWM, serial interfaces, flash ID and DDR3 | pp. 13–14 |
| `spi_loopback` | SPI1 exchanges data with a dedicated FPGA target through header jumpers | p. 15 |
| `i2c_loopback` | I²C1 transfers, repeated START and absent-target NACK | pp. 16 and 25 |

Start with **system_console**. Each loopback profile has its own top level and wiring. Disconnect power before changing jumpers and follow the pin map on page 23.

## Build the console

Use a Windows installation of Vivado 2026.1 with Artix-7 support, cable drivers and the Digilent board definition `digilentinc.com:arty-a7-100:part0:1.0`. Use Git and Python 3 in Ubuntu 22.04 on WSL 2. The build uses the checked-in Verilog and boot image. Bluespec and a RISC-V compiler are optional for regenerating sources separately.

### 1. Stage the inputs in Ubuntu

Use a shared drive so Windows and WSL operate on the same checkout. Change the example drive in both shells if needed.

```bash
mkdir -p /mnt/d/DREAM
cd /mnt/d/DREAM
git -c core.autocrlf=false clone https://github.com/noobmaster-04/vajra-arty-a7.git
cd vajra-arty-a7
sha256sum --quiet -c SHA256SUMS && python3 scripts/stage.py system_console
```

Staging checks the snapshot and creates `out/system_console`. If the directory exists, archive it before staging again. A checksum failure means a tracked input differs from the snapshot. Inspect the difference before proceeding.

### 2. Run Vivado in Windows PowerShell

Set the launcher path to your installation. Run this block in PowerShell, outside WSL.

```powershell
Set-Location D:\DREAM\vajra-arty-a7
$env:VIVADO_BAT = 'D:\Tools\2026.1\Vivado\bin\vivado.bat'
if (!(Test-Path $env:VIVADO_BAT)) { throw 'Check the Vivado installation path' }
$p = 'system_console'
.\scripts\build_arty.cmd $p
if ($LASTEXITCODE -ne 0) { throw 'Build failed. Inspect the profile logs.' }
$run = Join-Path 'out' $p
$bit = Join-Path $run 'fpga_project\c-class\c-class.runs\core_impl_1\fpga_top.bit'
if ($p -eq 'i2c_loopback') {
    $bit = Join-Path $run 'firmware_builds\i2c_loopback\i2c_loopback.bit'
}
Get-FileHash $bit -Algorithm SHA256
```

For a loopback build, change the profile in **both** steps. I²C updates boot RAM after routing. Program the updated `i2c_loopback.bit` selected above. The intermediate image contains the base firmware.

### 3. Program and check the board

1. Review `reports_final/timing_routed.rpt`, routing status, DRC and clock crossings under the profile directory. For I²C also review `firmware_builds/i2c_loopback/timing.rpt`.
2. Connect the board by USB. In Vivado Hardware Manager, open the target, select the XC7A100T and choose **Program Device** with the file identified by `$bit`.
3. Open the board’s serial port at **19200 baud, 8N1, no flow control**. Disable local echo and line editing. Press **CPU RESET**.
4. For the console, send `T`, then `?` after the prompt returns. Send individual characters without Enter. Extra line endings can produce `SKIP`.

```text
VAJRA H09 v1 | UART0
> T cause/id 00000007 00000000 PASS
```

The firmware retains the original H09 banner. A dash in the summary means no result in this session. Use `X` for a raw temperature reading and `G` to test a press and release of BTN0.

> **DDR3 overwrite warning** — Confirming `D` with `Y` overwrites 16 KiB at `0x8FFF0000–0x8FFF3FFF`. Only run it when this region is free. A pass covers that region alone.

## Implementation and verification

The [manifest](manifest.json) records these archived timing results. Record the hash and timing reports for each new build separately.

| Profile | Setup slack (ns) | Hold slack (ns) |
| --- | ---: | ---: |
| system_console | +1.274 | +0.015 |
| spi_loopback | +1.097 | +0.028 |
| i2c_loopback | +0.622 | +0.011 |

**Clock-domain crossing review remains open on all three profiles.** See page 24 for the affected clocks and review criteria. The archived designs met their timing constraints. Production sign-off is pending.

- The console board run passed the timer interrupt, temperature read, BTN0 and DDR3 scratch checks. The first flash ID read returned all ones. A retry returned two matching `0x012018` values.
- The dedicated SPI test passed 256 patterns and 1,000 transfers. The I²C test passed 1,000 transfers in each of the ordinary and repeated START modes. Run the NACK test last and reset afterward.
- The debug configuration supports single-stepping and software breakpoints in writable memory. It has zero hardware triggers. See pages 17–18 for OpenOCD and GDB.

## Source map

| Path | Contents |
| --- | --- |
| [soc](soc) | Bluespec sources, core configuration and address map |
| [fpga/rtl](fpga/rtl) | Captured Verilog consumed by staging |
| [fpga/arty-a7-100t](fpga/arty-a7-100t) | Board wrappers, constraints, IP generation and implementation Tcl |
| [firmware](firmware) | Boot images and bare-metal diagnostics |
| [scripts](scripts) | Staging, firmware compilation and Vivado launcher |
| [verification](verification) | Testbenches, debug scripts and bridge patches |

Changes under `soc/` do not automatically update `fpga/rtl/`. For source regeneration and firmware comparison, follow pages 6–8 of the manual. For failed builds, inspect the first failing log in order — `ip.log`, `project.log`, `implementation.log`, then `update.log` for I²C.

## Credits and licensing

This board port builds on IIT Madras’s [SHAKTI sp2020](https://gitlab.com/shaktiproject/sp2020) at commit `b01a32f7dd18c2e3511776baa0521fb7078e9f2b`. The architecture comparison uses the published snapshot at commit `2405e32`. See [COPYING](COPYING) for GNU GPL v3 and the individual source headers for component-specific notices.
