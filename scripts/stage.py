"""Materialize a saved FPGA input tree without running synthesis or modifying sources."""
import argparse
import hashlib
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BOARD = ROOT / "fpga/arty-a7-100t"
PROFILES = ("system_console", "i2c_loopback", "spi_loopback")


def stage(profile):
    dest = ROOT / "out" / profile
    if dest.exists():
        raise SystemExit(f"Output already exists: {dest}")
    for line in (ROOT / "SHA256SUMS").read_text().splitlines():
        expected, rel = line.split("  ", 1)
        if hashlib.sha256((ROOT / rel).read_bytes()).hexdigest() != expected:
            raise SystemExit(f"Snapshot changed: {rel}")
    selected = BOARD / profile
    rtl = dest / "build/hw/verilog"
    shutil.copytree(ROOT / "fpga/rtl", rtl)
    shutil.copytree(BOARD / "tcl", dest / "tcl")
    for name in ("constraints.xdc", "fpga_top.v"):
        shutil.copyfile(selected / name, dest / name)
    for name in ("jtag_internal.xdc", "jtag_constraints.xdc", "jtag_cdc_post_synth.tcl", "implement.tcl"):
        shutil.copyfile(BOARD / name, dest / name)
    fw = ROOT / "firmware" / profile / "boot.mem"
    if profile == "i2c_loopback":
        shutil.copyfile(selected / "i2c_target.v", rtl / "h14_target.v")
        shutil.copyfile(fw, dest / "i2c_loopback.mem")
        shutil.copyfile(BOARD / "update_firmware.tcl", dest / "update_firmware.tcl")
        fw = selected / "base_boot.mem"
    elif profile == "spi_loopback":
        shutil.copyfile(selected / "spi_target.v", rtl / "h15_spi.v")
    shutil.copyfile(fw, rtl / "boot.mem")
    print(dest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", choices=PROFILES, default="system_console", nargs="?")
    stage(parser.parse_args().profile)
