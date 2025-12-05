include build_scripts/config.mk

.PHONY: prog
prog: main.elf

include build_scripts/toolchain.mk

main.elf: main.c start.s
	@./toolchain/riscv32-unknown-elf/bin/riscv32-unknown-elf-gcc -o2 -march=rv32im -mabi=ilp32 -nostdlib -ffreestanding -T linker.ld -Wl,-Map Main.map -o main.elf main.c start.s