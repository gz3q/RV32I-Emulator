#ifndef INSTRUCTION_DECODER
#define INSTRUCTION_DECODER

#include <stdint.h>

// opcodes
#define OPCODE_REG_ARITH 0x33
#define OPCODE_JALR 0x67
#define OPCODE_LOADS 0x03
#define OPCODE_ALU 0x13
#define OPCODE_STORES 0x23
#define OPCODE_BRANCHES 0x63
#define OPCODE_LUI 0x37
#define OPCODE_AUIPC 0x17
#define OPCODE_JAL 0X6F
#define OPCODE_FENCE 0x0F

typedef enum {
  // status
  OP_INVALID = -2,       // invalid opcode
  OP_UNINITIALIZED = -1, // opcode recognised, but not in decoder logic

  // R-type
  OP_ADD,
  OP_SUB,
  OP_SLL,
  OP_SLT,
  OP_SLTU,
  OP_XOR,
  OP_SRL,
  OP_SRA,
  OP_OR,
  OP_AND,
  // I-type: jalr
  OP_JALR,
  // I-Type: loads
  OP_LB,
  OP_LH,
  OP_LW,
  OP_LBU,
  OP_LHU,
  // I-Type: register-imm
  OP_ADDI,
  OP_SLTI,
  OP_SLTIU,
  OP_XORI,
  OP_ORI,
  OP_ANDI,
  OP_SLLI,
  OP_SRLI,
  OP_SRAI,
  // S-Type
  OP_SB,
  OP_SH,
  OP_SW,
  // B-Type
  OP_BEQ,
  OP_BNE,
  OP_BLT,
  OP_BGE,
  OP_BLTU,
  OP_BGEU,
  // U-Type
  OP_LUI,
  OP_AUIPC,
  // J-Type
  OP_JAL,
  // TO BE IMPL.
  OP_FENCE,
  OP_ECALL,
  OP_EBREAK,
} Opcode;

typedef struct {
  Opcode opcode;
  uint8_t rd, rs1, rs2;
  int32_t imm;
  uint32_t raw;
} Instruction;

Instruction decode(uint32_t raw);
void print_instruction(Instruction i);

#endif
