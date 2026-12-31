#include "instruction_decoder.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

// ---------------------------------------------------------------------------
// HELPERS
// ---------------------------------------------------------------------------
static inline uint32_t bits(uint32_t x, int lo, int w) {
  return (x >> lo) & ((1u << w) - 1);
}

static int32_t signed_extension(uint32_t x, int width) {
  uint32_t sign = 1u << (width - 1);
  uint32_t mask = (1u << width) - 1;
  x &= mask;
  return ((int32_t)(x ^ sign) - sign);
}

#define OPCODE(i) bits(i, 0, 7)
#define RD(i) bits(i, 7, 5)
#define F3(i) bits(i, 12, 3)
#define RS1(i) bits(i, 15, 5)
#define RS2(i) bits(i, 20, 5)
#define SHAMT(i) bits(i, 20, 5);
#define F7(i) bits(i, 25, 7)
#define IMM11_0(i) bits(i, 20, 12)   // register-immediate imm[11:0]
#define IMM11_5(i) bits(i, 25, 7)    // stores imm[11:5]
#define IMM4_0(i) bits(i, 11, 5)     // stores imm[4:0]
#define IMM12(i) bits(i, 31, 1)      // branches imm[12]
#define IMM10_5(i) bits(i, 25, 6)    // branches imm[10:5]
#define IMM4_1(i) bits(i, 6, 6);     // branches imm[4:1]
#define IMM11(i) bits(i, 7, 1);      // branches imm[11]
#define IMM31_12(i) bits(i, 12, 20); // upper-immediate imm[31:12]
#define IMM20(i) bits(i, 31, 1);     // jump-&-link imm[20]
#define IMM10_1(i) bits(i, 21, 10);  // jump-&-link imm[10:1]
#define IMM11_jal(i) bits(i, 20, 1); // jump-&-link imm[11]
#define IMM19_12(i) bits(i, 12, 8);  // jump-&-link imm[19:12]

// ---------------------------------------------------------------------------
// DECODING - raw 32 bit to instruction
// ---------------------------------------------------------------------------

// --------- ! all reg names are stored here (refer to Opcode enum) ----------
static const Opcode r_codes[2][8] = {
    {OP_ADD, OP_SLL, OP_SLT, OP_SLTU, OP_XOR, OP_SRL, OP_OR, OP_AND}, // f7 = 0
    {[0] = OP_SUB, [5] = OP_SRA}, // f7 = 32;
};

// jalr has unique Opcode (I-type)

static const Opcode loads_i_codes[8] = {
    [0] = OP_LB, [1] = OP_LH, [2] = OP_LW, [4] = OP_LBU, [5] = OP_LHU};

// OP_SRAI is not included in this, as it shares f3 = 5 with OP_SRLI. The
// distinction is made in alu_i_decode bc OP_SRLI & OP_SRAI have diff f7
static const Opcode alu_i_codes[8] = {OP_ADDI, OP_SLLI, OP_SLTI, OP_SLTIU,
                                      OP_XORI, OP_SRLI, OP_ORI,  OP_ANDI};

// --------------------------------------------------------------------------

static void r_decode(uint32_t raw, Instruction *i) {
  uint32_t f7 = F7(raw);
  uint32_t f3 = F3(raw);

  if (f7 != 0 && f7 != 32) {
    return;
  }

  if ((f3 != 0 && f3 != 5) && (f7 == 32)) {
    return;
  }

  i->opcode = r_codes[f7 == 32][f3];
  i->rd = RD(raw);
  i->rs1 = RS1(raw);
  i->rs2 = RS2(raw);
}

static void jalr_i_decode(uint32_t raw, Instruction *i) {
  if (F3(raw) != 0) {
    return;
  }

  i->opcode = OP_JALR;
  i->rd = RD(raw);
  i->rs1 = RS1(raw);
  i->imm = signed_extension(IMM11_0(raw), 12);
}

static void loads_i_decode(uint32_t raw, Instruction *i) {
  uint32_t f3 = F3(raw);

  if (loads_i_codes[f3] != 0) {
    i->opcode = loads_i_codes[F3(raw)];
    i->rd = RD(raw);
    i->rs1 = RS1(raw);
    i->imm = signed_extension(IMM11_0(raw), 12);
  }

  return;
}

static void alu_i_decode(uint32_t raw, Instruction *i) {
  uint32_t f3 = F3(raw);
  uint32_t f7 = F7(raw);
  i->rd = RD(raw);
  i->rs1 = RS1(raw);

  // OP_SLLI, OP_SRLI, OP_SRAI use SHAMT & f7 in replacement of imm
  if (f3 == 1 || f3 == 5) {
    if (f7 == 0) {
      i->opcode = alu_i_codes[f3];
    } else if (f3 == 5 && f7 == 32) {
      i->opcode = OP_SRAI;
    }
    i->imm = (int32_t)SHAMT(raw);
    return;
  }

  i->opcode = alu_i_codes[f3];
  i->imm = signed_extension(IMM11_0(raw), 12);
}

// SBUJ coming later

// ---------------------------------------------------------------------------
// Decoding Main Logic
// ---------------------------------------------------------------------------

Instruction decode(uint32_t raw) {
  Instruction i = {.opcode = OP_INVALID, .raw = raw};

  switch (OPCODE(raw)) {
  case OP_INVALID:
    fprintf(stderr, "Invalid Instruction! insn - 0x%08x" PRIx32 "\n", i.raw);
    break;
  case OP_UNINITIALIZED:
    fprintf(stderr, "Uinitialized Instruction! insn - 0x%08x" PRIx32 "\n",
            i.raw);
    break;
  case OPCODE_REG_ARITH:
    r_decode(raw, &i);
    break;
  case OPCODE_JALR:
    jalr_i_decode(raw, &i);
    break;
  case OPCODE_LOADS:
    loads_i_decode(raw, &i);
    break;
  case OPCODE_ALU:
    alu_i_decode(raw, &i);
    break;
  // TO-DO
  case OPCODE_STORES:
  case OPCODE_BRANCHES:
  case OPCODE_LUI:
  case OPCODE_AUIPC:
  case OPCODE_JAL:
  case OPCODE_FENCE:
    i.opcode = OP_UNINITIALIZED;
    break;
  default:
    break;
  }

  return i;
}

// ---------------------------------------------------------------------------
// PRINTING - instructions printed
// ---------------------------------------------------------------------------
static const char *opcode_names[] = {
    [OP_ADD] = "add",      [OP_SUB] = "sub",     [OP_SLL] = "sll",
    [OP_SLT] = "slt",      [OP_SLTU] = "sltu",   [OP_XOR] = "xor",
    [OP_SRL] = "srl",      [OP_SRA] = "sra",     [OP_OR] = "or",
    [OP_AND] = "and",      [OP_JALR] = "jalr",   [OP_LB] = "lb",
    [OP_LH] = "lh",        [OP_LW] = "lw",       [OP_LBU] = "lbu",
    [OP_LHU] = "lhu",      [OP_ADDI] = "addi",   [OP_SLTI] = "slti",
    [OP_SLTIU] = "sltiu",  [OP_XORI] = "xori",   [OP_ORI] = "ori",
    [OP_ANDI] = "andi",    [OP_SLLI] = "slli",   [OP_SRLI] = "srli",
    [OP_SRAI] = "srai",    [OP_SB] = "sb",       [OP_SH] = "sh",
    [OP_SW] = "sw",        [OP_BEQ] = "beq",     [OP_BNE] = "bne",
    [OP_BLT] = "blt",      [OP_BGE] = "bge",     [OP_BLTU] = "bltu",
    [OP_BGEU] = "bgeu",    [OP_LUI] = "lui",     [OP_AUIPC] = "auipc",
    [OP_JAL] = "jal",      [OP_FENCE] = "fence", [OP_ECALL] = "ecall",
    [OP_EBREAK] = "ebreak"};

void print_instruction(Instruction i) {
  switch (i.opcode) {
  // op rd, rs1, rs2
  case OP_ADD:
  case OP_SUB:
  case OP_SLL:
  case OP_SLT:
  case OP_SLTU:
  case OP_XOR:
  case OP_SRL:
  case OP_SRA:
  case OP_OR:
  case OP_AND:
    printf("%s x%d, x%d, x%d\n", opcode_names[i.opcode], i.rd, i.rs1, i.rs2);
    break;
  // op rd, rs1, imm
  case OP_ADDI:
  case OP_SLTI:
  case OP_SLTIU:
  case OP_XORI:
  case OP_ORI:
  case OP_ANDI:
    printf("%s x%d, x%d, %" PRId32 "\n", opcode_names[i.opcode], i.rd, i.rs1,
           i.imm);
    break;
  // op rd, rs1, shamt (shamt is stored in i.imm)
  case OP_SLLI:
  case OP_SRLI:
  case OP_SRAI:
    printf("%s x%d, x%d, %" PRId32 "\n", opcode_names[i.opcode], i.rd, i.rs1,
           i.imm);
    break;
  // op rd, imm(rs1)
  case OP_LB:
  case OP_LH:
  case OP_LW:
  case OP_LBU:
  case OP_LHU:
  case OP_JALR:
    printf("%s x%d, %" PRId32 "(x%d)\n", opcode_names[i.opcode], i.rd, i.imm,
           i.rs1);
    break;
  // op rs2, imm(rs1)
  case OP_SB:
  case OP_SH:
  case OP_SW:
    printf("%s x%d, %" PRId32 "(x%d)\n", opcode_names[i.opcode], i.rs2, i.imm,
           i.rs1);
    break;
  // op rs1, rs2, label
  case OP_BEQ:
  case OP_BNE:
  case OP_BLT:
  case OP_BGE:
  case OP_BLTU:
  case OP_BGEU:
    // to impl.
    break;
  // op rd, imm
  case OP_LUI:
  case OP_AUIPC:
    printf("%s x%d, %" PRId32 "\n", opcode_names[i.opcode], i.rd, i.imm);
    break;
  // op rd, label
  case OP_JAL:
    // to impl.
    break;
  default:
    fprintf(stderr,
            "Error! Invalid instruction or something went wrong in the logic!");
  }
}
