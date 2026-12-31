// Tests for the R-type and I-type parts of decode().
//
//   gcc -std=c11 -Wall -Wextra -O2 instruction_decoder.c test_decoder.c -o
//   test_decoder
//   ./test_decoder
//
// Part 1: hand-readable cases, encoded by a real RISC-V assembler.
// Part 2: every possible R-type, ALU-immediate, load and JALR bit pattern.

#include "../instruction_decoder.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#define MAX_REPORTS 20 // don't flood the terminal if something is broken

static uint64_t checks = 0;
static uint64_t failures = 0;

static void show(const char *label, Instruction in) {
  printf("    %s op=%d rd=%d rs1=%d rs2=%d imm=%" PRId32 "\n", label,
         (int)in.opcode, in.rd, in.rs1, in.rs2, in.imm);
}

// Decodes raw and compares every field with what we expect.
// For invalid instructions only op matters, the other fields mean nothing.
static void check(uint32_t raw, Instruction want, const char *text) {
  Instruction got = decode(raw);
  int ok = got.opcode == want.opcode && got.raw == raw;
  if (want.opcode != OP_INVALID) {
    ok = ok && got.rd == want.rd && got.rs1 == want.rs1 &&
         got.rs2 == want.rs2 && got.imm == want.imm;
  }

  checks++;
  if (ok) {
    return;
  }
  failures++;
  if (failures <= MAX_REPORTS) {
    printf("  FAIL 0x%08" PRIX32 "  %s\n", raw, text);
    show("expected:", want);
    show("got:     ", got);
  }
}

// ---------------------------------------------------------------------------
// PART 1: known instructions
// ---------------------------------------------------------------------------
typedef struct {
  uint32_t raw;
  Instruction want; // {op, rd, rs1, rs2, imm, raw}; raw is checked separately
  const char *text;
} Case;

static const Case known[] = {
    {0x015580B3, {OP_ADD, 1, 11, 21, 0, 0}, "add x1, x11, x21"},
    {0x41660133, {OP_SUB, 2, 12, 22, 0, 0}, "sub x2, x12, x22"},
    {0x017691B3, {OP_SLL, 3, 13, 23, 0, 0}, "sll x3, x13, x23"},
    {0x01872233, {OP_SLT, 4, 14, 24, 0, 0}, "slt x4, x14, x24"},
    {0x0197B2B3, {OP_SLTU, 5, 15, 25, 0, 0}, "sltu x5, x15, x25"},
    {0x01A84333, {OP_XOR, 6, 16, 26, 0, 0}, "xor x6, x16, x26"},
    {0x01B8D3B3, {OP_SRL, 7, 17, 27, 0, 0}, "srl x7, x17, x27"},
    {0x41C95433, {OP_SRA, 8, 18, 28, 0, 0}, "sra x8, x18, x28"},
    {0x01D9E4B3, {OP_OR, 9, 19, 29, 0, 0}, "or x9, x19, x29"},
    {0x01EA7533, {OP_AND, 10, 20, 30, 0, 0}, "and x10, x20, x30"},
    {0x00000033, {OP_ADD, 0, 0, 0, 0, 0}, "add x0, x0, x0"},
    {0x01FF8FB3, {OP_ADD, 31, 31, 31, 0, 0}, "add x31, x31, x31"},
    {0x41F00FB3, {OP_SUB, 31, 0, 31, 0, 0}, "sub x31, x0, x31"},
    {0x400FD0B3, {OP_SRA, 1, 31, 0, 0, 0}, "sra x1, x31, x0"},
    {0x06430293, {OP_ADDI, 5, 6, 0, 100, 0}, "addi x5, x6, 100"},
    {0xF9C32293, {OP_SLTI, 5, 6, 0, -100, 0}, "slti x5, x6, -100"},
    {0x00133293, {OP_SLTIU, 5, 6, 0, 1, 0}, "sltiu x5, x6, 1"},
    {0xFFF34293, {OP_XORI, 5, 6, 0, -1, 0}, "xori x5, x6, -1"},
    {0x55536293, {OP_ORI, 5, 6, 0, 1365, 0}, "ori x5, x6, 1365"},
    {0xAAA37293, {OP_ANDI, 5, 6, 0, -1366, 0}, "andi x5, x6, -1366"},
    {0x00008F93, {OP_ADDI, 31, 1, 0, 0, 0}, "addi x31, x1, 0"},
    {0x00108F93, {OP_ADDI, 31, 1, 0, 1, 0}, "addi x31, x1, 1"},
    {0xFFF08F93, {OP_ADDI, 31, 1, 0, -1, 0}, "addi x31, x1, -1"},
    {0x7FF08F93, {OP_ADDI, 31, 1, 0, 2047, 0}, "addi x31, x1, 2047"},
    {0x80008F93, {OP_ADDI, 31, 1, 0, -2048, 0}, "addi x31, x1, -2048"},
    {0x00041393, {OP_SLLI, 7, 8, 0, 0, 0}, "slli x7, x8, 0"},
    {0x00141393, {OP_SLLI, 7, 8, 0, 1, 0}, "slli x7, x8, 1"},
    {0x01F41393, {OP_SLLI, 7, 8, 0, 31, 0}, "slli x7, x8, 31"},
    {0x00045393, {OP_SRLI, 7, 8, 0, 0, 0}, "srli x7, x8, 0"},
    {0x00145393, {OP_SRLI, 7, 8, 0, 1, 0}, "srli x7, x8, 1"},
    {0x01F45393, {OP_SRLI, 7, 8, 0, 31, 0}, "srli x7, x8, 31"},
    {0x40045393, {OP_SRAI, 7, 8, 0, 0, 0}, "srai x7, x8, 0"},
    {0x40145393, {OP_SRAI, 7, 8, 0, 1, 0}, "srai x7, x8, 1"},
    {0x41F45393, {OP_SRAI, 7, 8, 0, 31, 0}, "srai x7, x8, 31"},
    {0x00050483, {OP_LB, 9, 10, 0, 0, 0}, "lb x9, 0(x10)"},
    {0x00251483, {OP_LH, 9, 10, 0, 2, 0}, "lh x9, 2(x10)"},
    {0xFFC52483, {OP_LW, 9, 10, 0, -4, 0}, "lw x9, -4(x10)"},
    {0x7FF54483, {OP_LBU, 9, 10, 0, 2047, 0}, "lbu x9, 2047(x10)"},
    {0x80055483, {OP_LHU, 9, 10, 0, -2048, 0}, "lhu x9, -2048(x10)"},
    {0x00008067, {OP_JALR, 0, 1, 0, 0, 0}, "jalr x0, 0(x1)"},
    {0xFFC280E7, {OP_JALR, 1, 5, 0, -4, 0}, "jalr x1, -4(x5)"},
    {0x7FFF8FE7, {OP_JALR, 31, 31, 0, 2047, 0}, "jalr x31, 2047(x31)"},
    {0x80018167, {OP_JALR, 2, 3, 0, -2048, 0}, "jalr x2, -2048(x3)"},

    // must be rejected
    {0x023100B3, {OP_INVALID, 0, 0, 0, 0, 0}, "R-type, f7 = 1 (mul)"},
    {0x403170B3, {OP_INVALID, 0, 0, 0, 0, 0}, "and with f7 = 32"},
    {0x40311093, {OP_INVALID, 0, 0, 0, 0, 0}, "slli with f7 = 32"},
    {0x02315093, {OP_INVALID, 0, 0, 0, 0, 0}, "srli with f7 = 1"},
    {0x00813283, {OP_INVALID, 0, 0, 0, 0, 0}, "load with f3 = 3"},
    {0x00816283, {OP_INVALID, 0, 0, 0, 0, 0}, "load with f3 = 6"},
    {0x00817283, {OP_INVALID, 0, 0, 0, 0, 0}, "load with f3 = 7"},
    {0x00009067, {OP_INVALID, 0, 0, 0, 0, 0}, "jalr with f3 = 1"},
};

static void test_known(void) {
  for (size_t k = 0; k < sizeof known / sizeof known[0]; k++) {
    check(known[k].raw, known[k].want, known[k].text);
  }
}

// ---------------------------------------------------------------------------
// PART 2: every bit pattern
// These build an instruction from its fields, so we know the right answer.
// ---------------------------------------------------------------------------
static uint32_t make_r(uint32_t f7, uint32_t rs2, uint32_t rs1, uint32_t f3,
                       uint32_t rd) {
  return f7 << 25 | rs2 << 20 | rs1 << 15 | f3 << 12 | rd << 7 | 0x33;
}

static uint32_t make_i(int32_t imm, uint32_t rs1, uint32_t f3, uint32_t rd,
                       uint32_t opcode) {
  return ((uint32_t)imm & 0xFFF) << 20 | rs1 << 15 | f3 << 12 | rd << 7 |
         opcode;
}

static Opcode want_r(uint32_t f7, uint32_t f3) {
  switch (f7 << 4 | f3) { // f7 in the high hex digits, f3 in the last one
  case 0x000:
    return OP_ADD;
  case 0x200:
    return OP_SUB;
  case 0x001:
    return OP_SLL;
  case 0x002:
    return OP_SLT;
  case 0x003:
    return OP_SLTU;
  case 0x004:
    return OP_XOR;
  case 0x005:
    return OP_SRL;
  case 0x205:
    return OP_SRA;
  case 0x006:
    return OP_OR;
  case 0x007:
    return OP_AND;
  default:
    return OP_INVALID;
  }
}

static void test_all_r(void) {
  for (uint32_t f7 = 0; f7 < 128; f7++)
    for (uint32_t f3 = 0; f3 < 8; f3++)
      for (uint32_t rd = 0; rd < 32; rd++)
        for (uint32_t rs1 = 0; rs1 < 32; rs1++)
          for (uint32_t rs2 = 0; rs2 < 32; rs2++) {
            Instruction want = {want_r(f7, f3), (uint8_t)rd, (uint8_t)rs1,
                                (uint8_t)rs2,   0,           0};
            check(make_r(f7, rs2, rs1, f3, rd), want, "R-type sweep");
          }
}

// op and imm for an ALU-immediate instruction
static Instruction want_alu(int32_t imm, uint32_t f3) {
  Instruction want = {.opcode = OP_INVALID, .imm = imm};
  switch (f3) {
  case 0:
    want.opcode = OP_ADDI;
    break;
  case 2:
    want.opcode = OP_SLTI;
    break;
  case 3:
    want.opcode = OP_SLTIU;
    break;
  case 4:
    want.opcode = OP_XORI;
    break;
  case 6:
    want.opcode = OP_ORI;
    break;
  case 7:
    want.opcode = OP_ANDI;
    break;
  case 1: // shifts: the 12 bits must be exactly f7 + a shift of 0..31
    if (imm >= 0 && imm < 32)
      want.opcode = OP_SLLI;
    break;
  case 5:
    if (imm >= 0 && imm < 32)
      want.opcode = OP_SRLI;
    if (imm >= 1024 && imm < 1024 + 32) { // f7 = 32 adds 32 * 32 = 1024
      want.opcode = OP_SRAI;
      want.imm = imm - 1024;
    }
    break;
  }
  return want;
}

static Instruction want_load(int32_t imm, uint32_t f3) {
  Instruction want = {.opcode = OP_INVALID, .imm = imm};
  switch (f3) {
  case 0:
    want.opcode = OP_LB;
    break;
  case 1:
    want.opcode = OP_LH;
    break;
  case 2:
    want.opcode = OP_LW;
    break;
  case 4:
    want.opcode = OP_LBU;
    break;
  case 5:
    want.opcode = OP_LHU;
    break;
  }
  return want;
}

static Instruction want_jalr(int32_t imm, uint32_t f3) {
  Instruction want = {.opcode = f3 == 0 ? OP_JALR : OP_INVALID, .imm = imm};
  return want;
}

static void test_all_i(uint32_t opcodecode,
                       Instruction (*want_fn)(int32_t, uint32_t),
                       const char *text) {
  for (int32_t imm = -2048; imm <= 2047; imm++)
    for (uint32_t f3 = 0; f3 < 8; f3++) {
      Instruction want =
          want_fn(imm, f3); // rs2 stays 0, I-type doesn't have one
      for (uint32_t rd = 0; rd < 32; rd++)
        for (uint32_t rs1 = 0; rs1 < 32; rs1++) {
          want.rd = (uint8_t)rd;
          want.rs1 = (uint8_t)rs1;
          check(make_i(imm, rs1, f3, rd, opcodecode), want, text);
        }
    }
}

// ---------------------------------------------------------------------------
static void finish(const char *name) {
  static uint64_t old_checks = 0, old_failures = 0;
  uint64_t bad = failures - old_failures;
  printf("%s  %-20s %9" PRIu64 " checks, %" PRIu64 " failed\n",
         bad ? "FAIL" : "ok  ", name, checks - old_checks, bad);
  old_checks = checks;
  old_failures = failures;
}

int main(void) {
  test_known();
  finish("known instructions");
  test_all_r();
  finish("all R-type");
  test_all_i(0x13, want_alu, "ALU-immediate sweep");
  finish("all ALU-immediate");
  test_all_i(0x03, want_load, "load sweep");
  finish("all loads");
  test_all_i(0x67, want_jalr, "jalr sweep");
  finish("all jalr");

  printf("\n%s\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
  return failures ? 1 : 0;
}
