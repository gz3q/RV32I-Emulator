#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>

#define MEM_BASE 0x80000000
#define MEM_SIZE (1UL << 26)

typedef enum {
  MEM_OK = 0,
  MEM_ERR_ALLOC = -1, /* couldnt alloc guest RAM */
  MEM_ERR_FAULT = -2, /* guest addr/length is outside RAM */
  MEM_ERR_FILE = -3,  /* couldnt open/read program file */
  MEM_ERR_SIZE = -4,  /* program size is empty or larger than RAM*/
} MemStatus;

typedef struct {
  uint8_t *ram;
} Memory;

// Memory management
MemStatus memory_init(Memory *mem);
void memory_free(Memory *mem);

// Load from program file
MemStatus memory_load(Memory *mem, const char *path);

// As we can fetch and read 1, 2 or 4 bytes ---
// read
MemStatus memory_read8b(Memory *mem, uint32_t addr, uint8_t *out);
MemStatus memory_read16b(Memory *mem, uint32_t addr, uint16_t *out);
MemStatus memory_read32b(Memory *mem, uint32_t addr, uint32_t *out);

// write
MemStatus memory_write8b(Memory *mem, uint32_t addr, uint8_t value);
MemStatus memory_write16b(Memory *mem, uint32_t addr, uint16_t value);
MemStatus memory_write32b(Memory *mem, uint32_t addr, uint32_t value);

#endif
