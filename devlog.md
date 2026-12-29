# Devlog: Building an RV32I Emulator

**25–28 December 2026**

After the festive season, I’ve been easing back into my project of building an rv32i emulator.

Over the past few days, I’ve been reading through the [RISC-V unprivileged ISA documentation](https://docs.riscv.org/reference/isa/v20260120/unpriv/unpriv-index.html) and working on a basic encoder that interprets a 32-bit hexadecimal instruction and prints its output.

**Next step:** Split the current implementation into two parts; one for the core logic and one for printing (the decoder output).

