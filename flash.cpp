#include <stdint.h>
#include <Arduino.h>
#include "memory_manager.h"

// Include guards
#ifndef FLASH_CPP
#define FLASH_CPP

// Address of the flash page to write to
#define FLASH_PAGE_ADDRESS 32768

#define CHUNK_SIZE 128
#define PAGE_SIZE 4096
#define TOTAL_FLASH_LENGTH 524288   // 512kb on Microbit v2

// Literally can be any uint16 number.
#define FLASH_PROCESSID 39402

int currentPage = 83912561;
uint8_t* buffer;
const uint32_t DRIVE_SIZE = TOTAL_FLASH_LENGTH-FLASH_PAGE_ADDRESS;
bool modifications = false;


// Old notes about flash: 
// My findings:
// According to wikipedia:
// To erase a NOR flash cell (resetting it to the "1" state), a large voltage of the opposite
// polarity is applied between the CG and source terminal, pulling the electrons off the FG
// through quantum tunneling. Modern NOR flash memory chips are divided into erase segments 
// (often called blocks or sectors). The erase operation can be performed only on a
// block-wise basis; all the cells in an erase segment must be erased together.
// Programming of NOR cells, however, generally can be performed one byte or word at a 
// time.

// ERASING IS KEY!
// Writing likes size of 256 bytes; anything above will write 0's.
// Position can be set to any.

void init_flash() {
  buffer = os_malloc(PAGE_SIZE, FLASH_PROCESSID);
}

uint32_t get_drive_size() {
  return DRIVE_SIZE;
}


uint32_t raw_flash_read(uint32_t address) {
    return *(volatile uint32_t *)address;
}

int flashCount = 0;
bool extraBufferSwitch = 0;

void ch(int id) {
  Serial.println(id);
}

// ----------------------- ESSENTIALS. -----------------------

void flash_erase(uint32_t addr) {
  addr += FLASH_PAGE_ADDRESS;
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Een << NVMC_CONFIG_WEN_Pos;
    NRF_NVMC->ERASEPAGE = addr;
    while (NRF_NVMC->READY == NVMC_READY_READY_Busy) {}
    Serial.println("ERASE");
    flashCount++;
}

void raw_flash_write(uint32_t addr, uint32_t *data, uint32_t num_words) {
    // Write data to flash
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen << NVMC_CONFIG_WEN_Pos;
    for (uint32_t i = 0; i < num_words; i++) {
        *(volatile uint32_t *)(addr + (i * 4)) = data[i];
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy) {}
    }
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren << NVMC_CONFIG_WEN_Pos;

}

void flash_read(uint32_t addr, uint32_t size, uint8_t* ret) {
  if (size % 4 != 0) {
    Serial.println("ERR read size must be multiples of 4");
    return;
  }
  addr += FLASH_PAGE_ADDRESS;
  for (uint32_t i = 0; i < size; i+=4) {
    uint32_t word = raw_flash_read(addr+i);
    ret[i] = (word) & 0xFF;
    ret[i+1] = (word >> 8) & 0xFF;
    ret[i+2] = (word >> 16) & 0xFF;
    ret[i+3] = (word >> 24) & 0xFF;
  }
}

void flash_write(uint8_t *data, uint32_t addr, uint32_t size) {
  addr += FLASH_PAGE_ADDRESS;
  uint32_t size_words = size/4;
  uint32_t* b = (uint32_t*)os_malloc(size, FLASH_PROCESSID);
  uint32_t j = 0;
  for (uint32_t i = 0; i < size; i+=4) {
    b[j] = 0x00000000;
    b[j] |= (data[i]   & 0x000000FF);
    b[j] |= ((data[i+1] << 8) & 0x0000FF00);
    b[j] |= ((data[i+2] << 16) & 0x00FF0000);
    b[j] |= ((data[i+3] << 24) & 0xFF000000);
    j++;
  }
  raw_flash_write(addr, b, size_words);
  os_free((uint8_t*)b);
}

// ----------------------- ABSTRACTIONS -----------------------

// Writes a given buffer to a page
void write_page(uint32_t address, uint8_t* data) {
    // Serial.print("\nWrite: write page @ address ");
    // Serial.println(address);

    // Because it doesn't seem to like read and writes > 256 bytes, we'll
    // just write 256 bytes at a time
    uint8_t* temp = os_malloc(CHUNK_SIZE, FLASH_PROCESSID);
    for (uint32_t i=0; i<PAGE_SIZE; i+=CHUNK_SIZE) {
        for (uint32_t j=0; j<CHUNK_SIZE; j++) {
            temp[j] = data[i+j];
        }
        flash_write(temp, address+i, CHUNK_SIZE);
    }
    os_free(temp);
    // Serial.print("\nWrite: write page @ address ");
}


// Reads a given page
void read_page(uint32_t address, uint8_t* ret) {
    // Serial.print("Write: read page @ address");
    // Serial.println(address);
    // Because it doesn't seem to like reads bigger than 256 bytes, we'll
    // just read 256 bytes at a time
    uint8_t* chunkBuffer = os_malloc(CHUNK_SIZE, FLASH_PROCESSID);
    for (uint32_t i=0; i<PAGE_SIZE; i+=CHUNK_SIZE) {
        flash_read(address+i, CHUNK_SIZE, chunkBuffer);
        for (uint32_t j=0; j<CHUNK_SIZE; j++) {
            ret[i+j] = chunkBuffer[j];
        }
    }
    os_free(chunkBuffer);
}



// Backup data on the flash page, modify the buffer, erase it, and
// then write back the data
void flash_write_auto(uint32_t address, uint32_t size, uint8_t* data) {
  // Serial.print("write: Write @ address ");
  // Serial.println(address);
    if (address > DRIVE_SIZE) {
        Serial.print("ERROR Address out of bounds ");
        Serial.println(address);
        return;
    }

    if (modifications) {
        modifications = 0;
        // printf("FLASH BUFFER\n");
        flash_write_auto(currentPage*PAGE_SIZE, PAGE_SIZE, buffer);
        // Set to a high amount so that the buffer is force reloaded.
        currentPage = 34589;
    }

    uint32_t eraseAddress = address;
    if (address % PAGE_SIZE != 0)
        eraseAddress = address - (address % 4096);
    {
      // Check which memory we're using.
      
      uint8_t* backup = os_malloc(PAGE_SIZE, FLASH_PROCESSID);
      read_page(eraseAddress, backup);
        
        // Serial.println("Page read data: ");
        // for (int i = 0; i < PAGE_SIZE; i++) {
        //   Serial.print(int(backup[i])); Serial.print(" ");
        // }
        

        // Modify our backup with the data we want to write
        uint32_t backupWriteIndex = address % PAGE_SIZE;
        for (uint32_t i=0; i<size; i++) {
            // Don't write over the limit if the data spans multiple pages
            if (backupWriteIndex >= PAGE_SIZE) {
                // Serial.print("\nWrite: reached end of page, breaking");
                break;
            }
            backup[backupWriteIndex] = data[i];
            // Serial.print(backupWriteIndex); Serial.print(" ");
            backupWriteIndex++;
        }
        // Serial.print("\nWrite: modify backup\n");

        // Serial.print("\nWrite: erase flash page");
        flash_erase(eraseAddress);
        // Serial.print("\nWrite: writing new data to flash");
        write_page(eraseAddress, backup);
        os_free(backup);
        
        // Set this to something super high so that the buffer is force reloaded.
        currentPage = 23904587;
    }
    
    // Sometimes we might be writing on two or more pages. In this case,
    // we must recursively call write on the next page
    if ((address % PAGE_SIZE) + size > PAGE_SIZE) {
        // Serial.print("\nWrite: spans over several pages, recursively going to next page...");
        uint32_t nextAddress = eraseAddress + PAGE_SIZE;
        uint32_t nextSize = size - (PAGE_SIZE - (address % PAGE_SIZE));
        // Serial.print("\nWrite: nextAddress: %d, nextSize: %d", nextAddress, nextSize);

        // We must split the data into two buffers
        uint8_t* nextData = os_malloc(PAGE_SIZE, FLASH_PROCESSID);

        // Copy the data from the end of the first buffer to the start of the second
        // Serial.print("\nWrite: splitting...\n");
        for (uint32_t i=0; i<nextSize; i++) {
            nextData[i] = data[i + (PAGE_SIZE - (address % PAGE_SIZE))];
            // Serial.print(" ");
            // Serial.print(nextData[i]);
            // Serial.print(" ");
        }
        // Serial.print("\nWrite: going into new write");
        flash_write_auto(nextAddress, nextSize, nextData);
        os_free(nextData);
    }
    // Serial.print("\nWrite: Done\n");
}


void update_flash() {
    if (modifications) {
        // printf("UPDATE FLASH BUFFER\n");
        modifications = 0;
        flash_write_auto(currentPage*PAGE_SIZE, PAGE_SIZE, buffer);
        // Set to a high amount so that the buffer is force reloaded.
        currentPage = 34589;
    }
}


void display_flash(uint32_t writePos) {
    uint8_t* chunkBuffer = os_malloc(CHUNK_SIZE, FLASH_PROCESSID);
    flash_read(writePos, CHUNK_SIZE, chunkBuffer);

    for (uint32_t i = 0; i < CHUNK_SIZE; i++) {
        Serial.print(" ");
        Serial.print(char(chunkBuffer[i]));
    }
    Serial.println();
    os_free(chunkBuffer);
}


void write_byte(uint32_t address, uint8_t data) {

    if (address > DRIVE_SIZE) {
        Serial.print("ERROR Address out of bounds ");
        Serial.println(address);
        return;
    }

    uint32_t page = address / PAGE_SIZE;
    uint32_t bufferIndex = address % PAGE_SIZE;

    // Must load a new page
    if (page != currentPage) {
        // Write the old page.
        if (modifications) {
            // printf("WRITE FLASH BUFFER\n");
            modifications = 0;
            flash_write_auto(currentPage*PAGE_SIZE, PAGE_SIZE, buffer);
        }
        currentPage = page;

        flash_read(page*PAGE_SIZE, PAGE_SIZE, buffer);
    }

    // Write the byte
    buffer[bufferIndex] = data;

    modifications = 1;
}

void write_word(uint32_t address, uint32_t data) {
    for (uint32_t i = 0; i < 4; i++) {
        write_byte(address+i, (data >> (8*i)) & 0xFF);
    }
}

uint8_t direct_get_byte(uint32_t address) {
    if (address > DRIVE_SIZE) {
        Serial.print("ERROR Address out of bounds ");
        Serial.println(address);
        return 0;
    }

    uint32_t page = address / PAGE_SIZE;
    uint32_t bufferIndex = address % PAGE_SIZE;

    // Must load a new page
    if (page != currentPage) {
        if (modifications) {
            // printf("READ FLASH BUFFER\n");
            modifications = 0;
            
            flash_write_auto(currentPage*PAGE_SIZE, PAGE_SIZE, buffer);
        }
        currentPage = page;

        flash_read(page*PAGE_SIZE, PAGE_SIZE, buffer);
    }

    return buffer[bufferIndex];
}

uint32_t direct_get_word(uint32_t address) {
    int word = 0;
    for (uint32_t i = 0; i < 4; i++) {
        word |= direct_get_byte(address+i) << (8*i);
    }
    return word;
}


#endif