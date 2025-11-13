#include <stdint.h>
#include <Arduino.h>
#include "memory_manager.h"

#define CHUNK_SIZE 128
#define PAGE_SIZE 4096

void init_flash();

uint32_t get_drive_size();

// Reset a page to all 1's. WARNING: make sure addr aligns to the page size of 4092 bytes.
void flash_erase(uint32_t addr);

// Reads size bytes from addr in flash. UNTESTED: If we can read a page > 256 bytes.
void flash_read(uint32_t addr, uint32_t size, uint8_t* ret);

// Writes data to flash, you'll need to flash_erase a page first. If ya wanna know why,
// search up how flash memory works.
void flash_write(uint8_t *data, uint32_t addr, uint32_t size);

// Automatically erases pages and writes the data for you. It even writes data that spans
// 2 or more pages!
void flash_write_auto(uint32_t address, uint32_t size, uint8_t* data);


void update_flash();


// Debug thing for reading flash.
void display_flash(uint32_t writePos);


void write_byte(uint32_t address, uint8_t data);

void write_word(uint32_t address, uint32_t data);

uint8_t direct_get_byte(uint32_t address);

uint32_t direct_get_word(uint32_t address);
