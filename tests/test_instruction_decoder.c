/**
 * @file test_instruction_decoder.c
 * @brief tests for instruction_decoder.c
 */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../instruction_decoder.h"

// ---------------------------------------------------------------------------
// Test helpers: no need to change these when adding tests
// ---------------------------------------------------------------------------
struct test_case {
  const char *name;
  uint32_t instruction;
  const char *expected; // exact text the function should print
};

static int run = 0, failed = 0;

#define COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))

// Builds an I-type instruction
#define I_TYPE(imm, rs1, f3, rd, op)                                           \
  ((((uint32_t)(imm) & 0xFFFu) << 20) | ((uint32_t)(rs1) << 15) |              \
   ((uint32_t)(f3) << 12) | ((uint32_t)(rd) << 7) | (uint32_t)(op))

static void die(const char *what) {
  perror(what);
  exit(2);
}

// Calls fn(instruction) and stores whatever it prints to stdout in buf.
static void capture(void (*fn)(uint32_t), uint32_t instruction, char *buf,
                    size_t size) {
  fflush(stdout);
  int saved = dup(STDOUT_FILENO);
  FILE *tmp = tmpfile();
  if (saved < 0 || tmp == NULL)
    die("capture setup");
  if (dup2(fileno(tmp), STDOUT_FILENO) < 0)
    die("dup2");

  fn(instruction);

  fflush(stdout);
  if (dup2(saved, STDOUT_FILENO) < 0)
    die("dup2");
  close(saved);

  rewind(tmp);
  size_t len = fread(buf, 1, size - 1, tmp);
  buf[len] = '\0';
  fclose(tmp);
}

static void run_tests(const char *group, void (*fn)(uint32_t),
                      const struct test_case *tests, size_t n) {
  printf("%s\n", group);
  for (size_t i = 0; i < n; i++) {
    char actual[512];
    capture(fn, tests[i].instruction, actual, sizeof actual);

    run++;
    if (strcmp(actual, tests[i].expected) == 0) {
      printf("  PASS: %s\n", tests[i].name);
    } else {
      failed++;
      printf("  FAIL: %s (instruction 0x%08x)\n", tests[i].name,
             (unsigned)tests[i].instruction);
      printf("    expected: %s\n", tests[i].expected);
      printf("    got:      %s\n", actual);
    }
  }
}

// ---------------------------------------------------------------------------
// add a test function with its own table here
// ---------------------------------------------------------------------------
#define OP_JALR 0x67

static void test_jalr(void) {
  static const char bad_f3[] = "Invalid JALR instruction! f3 should be 000.\n";

  const struct test_case tests[] = {
      // name                 instruction                       expected
      {"ret (raw encoding)", 0x00008067, "jalr x0, 0(x1)\n"},
      {"positive offset", I_TYPE(8, 5, 0, 1, OP_JALR), "jalr x1, 8(x5)\n"},
      {"negative offset", I_TYPE(-4, 2, 0, 1, OP_JALR), "jalr x1, -4(x2)\n"},
      {"offset -1", I_TYPE(-1, 2, 0, 1, OP_JALR), "jalr x1, -1(x2)\n"},
      {"largest offset", I_TYPE(2047, 6, 0, 7, OP_JALR), "jalr x7, 2047(x6)\n"},
      {"smallest offset", I_TYPE(-2048, 6, 0, 7, OP_JALR),
       "jalr x7, -2048(x6)\n"},
      {"highest registers", I_TYPE(0, 31, 0, 31, OP_JALR),
       "jalr x31, 0(x31)\n"},
      {"f3 = 1 is rejected", I_TYPE(8, 5, 1, 1, OP_JALR), bad_f3},
      {"f3 = 7 is rejected", I_TYPE(8, 5, 7, 1, OP_JALR), bad_f3},
  };
  run_tests("opcode_jalr", opcode_jalr, tests, COUNT(tests));
}

// ---------------------------------------------------------------------------
// call the test function here
// ---------------------------------------------------------------------------
int main(void) {
  test_jalr();

  printf("\n%d/%d passed\n", run - failed, run);
  return failed != 0;
}
