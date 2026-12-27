from pathlib import Path
import subprocess
import struct
import re

root = Path(__file__).resolve().parent
elf = root / "boot.shakti"
binary = root / "boot.bin"

BASE = 0x1000
SIZE = 8192
STACK_RESERVE = 2048

header = elf.read_bytes()

assert header[:6] == b"\x7fELF\x02\x01"
assert struct.unpack_from("<H", header, 18)[0] == 243

entry = struct.unpack_from("<Q", header, 24)[0]
assert entry == BASE, f"Incorrect entry: {entry:#x}"

report = subprocess.check_output(
    ["riscv64-unknown-elf-objdump", "-h", str(elf)],
    text=True
)

sections = []
lines = report.splitlines()

for i, line in enumerate(lines[:-1]):
    match = re.match(
        r"\s*\d+\s+(\S+)\s+([0-9a-fA-F]+)"
        r"\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)",
        line
    )

    if match and "ALLOC" in lines[i + 1]:
        name, size, vma, lma = match.groups()
        size, vma, lma = map(
            lambda x: int(x, 16), (size, vma, lma)
        )

        if size:
            assert vma == lma, f"LMA mismatch: {name}"
            assert BASE <= vma
            assert vma + size <= BASE + SIZE - STACK_RESERVE
            sections.append((name, vma, size))

assert sections
assert min(s[1] for s in sections) == BASE

subprocess.run(
    ["riscv64-unknown-elf-objcopy",
     "-O", "binary", str(elf), str(binary)],
    check=True
)

data = binary.read_bytes()
assert 0 < len(data) <= SIZE - STACK_RESERVE

image = data.ljust(SIZE, b"\x00")

with (root / "boot.mem").open("w") as f:
    for i in range(0, SIZE, 4):
        word = int.from_bytes(image[i:i+4], "little")
        f.write(f"{word:08x}\n")

print(f"ELF entry: {entry:#x}")
print(f"Firmware binary: {len(data)} bytes")
print(f"Memory image: {SIZE} bytes")
print(f"Memory words: {SIZE // 4}")
print("boot.mem generated successfully")
