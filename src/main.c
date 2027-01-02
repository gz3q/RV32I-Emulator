#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "instruction_decoder.h"

int main() {
  char input[32];

  printf("Enter a hex instruction (32 bits / 8 hex digits): ");

  if (fgets(input, sizeof(input), stdin) == NULL) {
    fprintf(stderr, "Input failed.\n");
    return 1;
  }

  input[strcspn(input, "\n")] = '\0';

  char *hex = input;
  if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) {
    hex += 2;
  }

  if (strlen(hex) != 8) {
    fprintf(stderr, "Invalid hex length. Enter 8 hex digits.\n");
    return 1;
  }

  for (int i = 0; i < 8; i++) {
    if (!isxdigit((unsigned char)hex[i])) {
      fprintf(stderr, "Invalid hex digit.\n");
      return 1;
    }
  }

  uint32_t instruction = (uint32_t)strtoul(hex, NULL, 16);
  printf("Instruction: 0x%08X\n", instruction);

  print_instruction(decode(instruction));
}
