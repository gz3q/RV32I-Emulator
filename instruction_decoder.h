#ifndef INSTRUCTION_DECODER
#define INSTRUCTION_DECODER

#include <stdint.h>

enum {
  OPCODE_LUI = 0x37,
  OPCODE_AUIPC = 0x17,
  OPCODE_JAL = 0x6F,
  OPCODE_JALR = 0x67,
  OPCODE_BRANCHES = 0x63,
  OPCODE_LOADS = 0x03,
  OPCODE_STORES = 0x23,
  OPCODE_ALU = 0x13,
  OPCODE_REG_ARITH = 0x33,
  OPCODE_FENCE = 0x0F
  // to impl. ECALL and EBREAK
};

// for each type, we need to have functions that take in the 32 bit, and then
// call other helper functions, then these functions print out the shit
//
// for now, return type is void bc we are just printing it out

// central func which checks and validates opcodes
void opcode_manager(uint32_t instruction);

// funcs for each opcode
// R-type
void opcode_r(uint32_t instruction);
// I-type (jalr, loads, alu)
void opcode_i_jalr(uint32_t instruction);
void opcode_i_loads(uint32_t instruction);
void opcode_i_alu(uint32_t instruction);

#endif
