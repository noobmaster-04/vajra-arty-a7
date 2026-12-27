#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
name=${1:?Provide a diagnostic name}
case "$name" in
  system_console|i2c_loopback|spi_loopback) mode=zig ;;
  gpio_output|uart_receive|clint_timer|pwm_registers|pwm_loopback|uart_boot) mode=gcc ;;
  *) exit 2 ;;
esac
SOC="$PWD/soc"
app="$PWD/firmware/$name"
work="$PWD/out/firmware/$name"
mkdir -p "$(dirname "$work")"
mkdir "$work"
cp "$app"/*.c "$work/"
for f in "$app"/*.h; do if test -f "$f"; then cp "$f" "$work/"; fi; done
if [[ $mode == zig ]]; then
  cp firmware/common/{boot.ld,encoding.h,crt.S,make_mem.py} "$work/"
  cd "$work"
zig cc -target riscv64-freestanding-none -mcpu=generic_rv64+m+a+c+zicsr -mabi=lp64 -mcmodel=medany -msmall-data-limit=0 -DNDEBUG -fno-sanitize=all -Oz -g -fno-stack-protector -fno-builtin -nostdlib -D__ASSEMBLY__=1 -I. -Wl,-T,boot.ld -mno-relax crt.S boot.c -o boot.shakti
python3 make_mem.py
else
  cp firmware/common/elf_to_mem.py "$work/"
  cd "$work"
riscv64-unknown-elf-gcc \
-march=rv64imac \
-mabi=lp64 \
-mcmodel=medany \
-msmall-data-limit=0 \
-O2 \
-ffreestanding \
-fno-builtin \
-nostdlib \
-nostartfiles \
-static \
-D__ASSEMBLY__=1 \
-I"$SOC/boot-code" \
-T "$SOC/boot-code/bootlink.ld" \
-Wl,--no-relax \
-Wl,-Map=boot.map \
"$SOC/boot-code/crt.S" \
boot.c \
-o boot.shakti

riscv64-unknown-elf-size boot.shakti

riscv64-unknown-elf-objdump -d \
boot.shakti > boot.dump

python3 elf_to_mem.py

test "$(wc -l < boot.mem)" -eq 2048

fi
cmp "$app/boot.mem" boot.mem
