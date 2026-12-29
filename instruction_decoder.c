#include "instruction_decoder.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

// ---------------------------------------------------------------------------
// HELPER FUNCTIONS (fwd-declared)
// ---------------------------------------------------------------------------
static inline uint32_t bits(uint32_t x, int lo, int w) {
  return (x >> lo) & ((1u << w) - 1);
}

int32_t signed_extension(uint32_t imm12) {
  imm12 &= 0xFFF;

  int32_t signed_bit = imm12 >> 11;
  if (signed_bit) {
    return (int32_t)(imm12 | 0xFFFFF000);
  }

  return (int32_t)imm12;
}

static const char *r_names[2][8] = {
    {"add", "sll", "slt", "sltu", "xor", "srl", "or", "and"}, // f7 = 0
    {"sub", NULL, NULL, NULL, NULL, "sra", NULL, NULL}};      // f7 = 32

static const char *load_i_names[6] = {"lb", "lh", "lw", NULL, "lbu", "lhu"};

static const char *alu_i_names[2][8] = {
    {"addi", "slli", "slti", "sltiu", "xori", "srli", "ori",
     "andi"},                                                // f7 = - or 0
    {NULL, NULL, NULL, NULL, NULL, "srai", NULL, NULL, NULL} // f7 = 32
};

// imm12 - 12-bit length immediate
// imm_12 - specific bit
#define OPCODE(i) bits(i, 0, 7)
#define RD(i) bits(i, 7, 5)
#define F3(i) bits(i, 12, 3)
#define RS1(i) bits(i, 15, 5)
#define RS2(i) bits(i, 20, 5)
#define F7(i) bits(i, 25, 7)
#define IMM12(i) bits(i, 20, 12) // register-immediate imm[11:0]
#define IMM7(i) bits(i, 25, 7)   // stores imm[11:5]
#define IMM5(i) bits(i, 0, 5)    // stores imm[4:0]
#define IMM_12(i) bits(i, 31, 1) // branches 12
#define IMM6(i) bits(i, 25, 6)   // branches imm[10:5]

// ---------------------------------------------------------------------------
// function manager
// ---------------------------------------------------------------------------
void opcode_manager(uint32_t instruction) {
  uint32_t opcode = OPCODE(instruction);
  switch (opcode) {
  case OPCODE_REG_ARITH:
    opcode_r(instruction);
    break;
  case OPCODE_JALR:
    opcode_i_jalr(instruction);
    break;
  case OPCODE_LOADS:
    opcode_i_loads(instruction);
    break;
  case OPCODE_ALU:
    break;
  case OPCODE_STORES:
    break;
  case OPCODE_BRANCHES:
    break;
  case OPCODE_LUI:
    break;
  case OPCODE_AUIPC:
    break;
  case OPCODE_JAL:
    break;
  case OPCODE_FENCE:
    break;
  default:
    fprintf(stderr,
            "Invalid instruction! no opcode exists like that! opcode - %" PRIu32
            "\n",
            opcode);
  }
}

// ---------------------------------------------------------------------------
// RISBUJ core formats functions
// ---------------------------------------------------------------------------

void opcode_r(uint32_t i) {
  uint32_t f7 = F7(i);
  uint32_t rs2 = RS2(i);
  uint32_t rs1 = RS1(i);
  uint32_t rd = RD(i);
  const char *name = NULL;

  // source and destination registers check
  if (rd > 31 || rd < 0) {
    fprintf(stderr, "Invalid destination register! rd - %" PRIu8 "\n", rd);
    return;
  }
  if (rs1 > 31 || rs1 < 0 || rs2 > 31 || rs2 < 0) {
    fprintf(stderr,
            "Invalid source registers! rs1 - %" PRIu8 ", rs2 - %" PRIu8 "\n",
            rs1, rs2);
    return;
  }

  // f7 check
  if (f7 != 0 && f7 != 32) {
    fprintf(stderr, "Invalid f7!");
    return;
  }

  name = r_names[f7 == 32][F3(i)];

  if (name == NULL) {
    fprintf(stderr, "Invalid R-Type i: 0x%08X" PRIu32 "\n", i);
    return;
  }

  printf("%s x%" PRIu32 ", x%" PRIu32 ", x%" PRIu32 "\n", name, rd, rs1, rs2);
}

void opcode_i_jalr(uint32_t i) {
  uint32_t imm12 = IMM12(i);
  uint32_t rs1 = RS1(i);
  uint32_t rd = RD(i);

  // source and destination registers check
  if (rd > 31 || rd < 0) {
    fprintf(stderr, "Invalid destination register! rd - %" PRIu8 "\n", rd);
    return;
  }
  if (rs1 > 31 || rs1 < 0) {
    fprintf(stderr, "Invalid source registers! rs1 - %" PRIu8 "\n", rs1);
    return;
  }

  // f7 check
  if (F3(i) != 0) {
    fprintf(stderr, "Invalid JALR i! f3 should be 000.\n");
    return;
  }

  int32_t imm12_sext = signed_extension(imm12);

  printf("jalr x%" PRIu32 ", %" PRId32 "(x%" PRIu32 ")\n", rd, imm12_sext, rs1);
}

void opcode_i_loads(uint32_t i) {
  uint32_t imm12 = IMM12(i);
  uint32_t rs1 = RS1(i);
  uint32_t rd = RD(i);
  const char *name = NULL;

  // source and destination registers check
  if (rd > 31 || rd < 0) {
    fprintf(stderr, "Invalid destination register! rd - %" PRIu8 "\n", rd);
    return;
  }
  if (rs1 > 31 || rs1 < 0) {
    fprintf(stderr, "Invalid source registers! rs1 - %" PRIu8 "\n", rs1);
    return;
  }

  int32_t imm12_sext = signed_extension(imm12);

  name = load_i_names[F3(i)];

  if (name == NULL) {
    fprintf(stderr, "Invalid I-Type i: 0x%08X" PRIu32 "\n", i);
    return;
  }

  printf("%s x%" PRIu8 ", %" PRId32 "(x%" PRIu8 ")\n", name, rd, imm12_sext,
         rs1);
  return;
}
