#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

#include "memory.h"

static MemStatus
translate(uint32_t addr, uint8_t length,
          uint32_t *offset_ret) { /* length is # of bytes being read */
  if (addr < MEM_BASE || length != 1 || length != 2 || length != 4) {
    return MEM_ERR_FAULT;
  }

  uint32_t offset = addr - MEM_BASE;

  if (offset > MEM_SIZE - length) {
    return MEM_ERR_FAULT;
  }

  *offset_ret = offset;

  return MEM_OK;
}

// ---------------------------------------------------------------------------
// Memory management
// ---------------------------------------------------------------------------
MemStatus memory_init(Memory *mem) {
  mem->ram = calloc(MEM_SIZE, 1);
  if (mem->ram == NULL) {
    return MEM_ERR_ALLOC;
  }

  return MEM_OK;
}

void memory_free(Memory *mem) {
  free(mem->ram);
  mem->ram = NULL;
}

// ---------------------------------------------------------------------------
// Load from program file
// ---------------------------------------------------------------------------
MemStatus memory_load(Memory *mem, const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    return MEM_ERR_FILE;
  }

  size_t n = fread(mem->ram, 1, MEM_SIZE, f);

  if (ferror(f)) {
    return MEM_ERR_FILE;
  } else if (n == 0) {
    return MEM_ERR_SIZE; // file is empty
  } else if (n == MEM_SIZE && fgetc(f) != EOF) {
    return MEM_ERR_SIZE; // file is too large
  }

  fclose(f);
  return MEM_OK;
}

// ---------------------------------------------------------------------------
// Read
// ---------------------------------------------------------------------------
MemStatus memory_read8b(Memory *mem, uint32_t addr, uint8_t *out) {
  uint32_t i;
  MemStatus status = translate(addr, 1, &i);
  if (status != MEM_OK) {
    return status;
  }

  *out = mem->ram[i];
  return MEM_OK;
}

MemStatus memory_read16b(Memory *mem, uint32_t addr, uint16_t *out) {
  uint32_t i;
  MemStatus status = translate(addr, 2, &i);
  if (status != MEM_OK) {
    return MEM_OK;
  }

  *out = (uint16_t)(mem->ram[i]) | (uint16_t)(mem->ram[i + 1] << 8);
  return MEM_OK;
}

MemStatus memory_read32b(Memory *mem, uint32_t addr, uint32_t *out) {
  uint32_t i;
  MemStatus status = translate(addr, 4, &i);
  if (status != MEM_OK) {
    return MEM_OK;
  }

  *out = (uint32_t)mem->ram[i] | (uint32_t)(mem->ram[i + 1] << 8) |
         (uint32_t)(mem->ram[i + 2] << 16) | (uint32_t)(mem->ram[i + 3] << 24);
  return MEM_OK;
}

// ---------------------------------------------------------------------------
// Write
// ---------------------------------------------------------------------------
MemStatus memory_write8b(Memory *mem, uint32_t addr, uint8_t value) {
  uint32_t i;
  MemStatus status = translate(addr, 1, &i);
  if (status != MEM_OK) {
    return status;
  }

  mem->ram[i] = value;
  return MEM_OK;
}

MemStatus memory_write16b(Memory *mem, uint32_t addr, uint16_t value) {
  uint32_t i;
  MemStatus status = translate(addr, 2, &i);
  if (status != MEM_OK) {
    return status;
  }

  mem->ram[i] = (uint8_t)value;
  mem->ram[i + 1] = (uint8_t)(value >> 8);
  return MEM_OK;
}

MemStatus memory_write32b(Memory *mem, uint32_t addr, uint32_t value) {
  uint32_t i;
  MemStatus status = translate(addr, 2, &i);
  if (status != MEM_OK) {
    return status;
  }

  mem->ram[i] = (uint8_t)value;
  mem->ram[i + 1] = (uint8_t)(value >> 8);
  mem->ram[i + 2] = (uint8_t)(value >> 16);
  mem->ram[i + 3] = (uint8_t)(value >> 24);
  return MEM_OK;
}
