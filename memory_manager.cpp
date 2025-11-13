#include <stdint.h>
#include <Arduino.h>

#ifndef MEMORY_MANAGEMENT_CPP
#define MEMORY_MANAGEMENT_CPP


#define MEM_SIZE 98304
#define CHUNK_SIZE 128
#define PAGE_SIZE 4096

#define SAFE_NUMBER 0
#define HEADER_SIZE 4
#define NO_PROCESS 0
#define DEBUG_MODE 0



// Headers for mem block
// xxyy000000...
// xx - block size (not including header)
// yy - process ID

uint8_t mem[MEM_SIZE];
uint16_t processes_array[128];

void memory_management_init() {
    // Write 0's to the mem.
    for (int i = 0; i < MEM_SIZE; i++) {
        mem[i] = 0;
    }

    for (int i = 0; i < 128; i++) {
      processes_array[i] = 0;
    }
}

void debug_addProcess(uint16_t processID) {
  if (DEBUG_MODE) {
  bool found = false;
  int i = -1;
  int newSlot = 0;
  while (i < 128) {
    i++;
    if (processes_array[i] == processID) return;
    if (processes_array[i] == NO_PROCESS) {
      if (!found) {
        found = true;
        newSlot = i;
      }
    }
  }
  if (found) {
    processes_array[newSlot] = processID;
  }
  else {
    //Serial.println("DEBUG ERROR too many processes");
  }
  }
}

void debug_display(uint8_t* addr) {
  if (DEBUG_MODE) {
    printf("\n");
    // Print out the mem buffer to the terminal
    uint8_t* l = addr+128;
    //Serial.println("I N T :");
    for (uint8_t* i = addr; i < l; i++) {
        //Serial.print(int(*i));
        //Serial.print(" ");
        if ((int)i % 32 == 0) {
            //Serial.println();
        }
    }
    //Serial.println("C H A R :");
    for (uint8_t* i = addr; i < l; i++) {
        //Serial.print(char(*i));
        //Serial.print(" ");
        if ((int)i % 32 == 0) {
            //Serial.println();
        }
    }
}
}

void debug_checkProcessExists(uint16_t processID, uint8_t* currentAddr) {
  if (DEBUG_MODE) {
  if (debug_checkProcessExists == NO_PROCESS) return;
  bool found = false;
  int i = 0;
  while (i < 128 && !found) {
    if (processes_array[i++] == processID) found = true;
  }

  if (!found) {
    //Serial.println("WARNING process doesn't exist in current runtime state, here's my view of the memory:");
    debug_display(currentAddr-16);
    
    //Serial.println("*** Press A to continue ***");
    // While being pressed
    while (digitalRead(5)) {
      delay(10);
    }
    // While being pressed
    while (!digitalRead(5)) {
      delay(10);
    }
  }
  }
}

void err_bap() {
  pinMode(27, OUTPUT);
  analogWrite(27, 1024);
  delay(1);
  analogWrite(27, 0);
  delay(1);
  analogWrite(27, 1024);
  delay(1);
  analogWrite(27, 0);
}

// OS error when system runs out of memory.
void notEnoughMemory_exception() {
    Serial.println("ERR NOT ENOUGH MEMORY");
    // TODO: add some memory-saving technique (like clearing background apps)
    // rather than just giving up so easily.
    while (1) {
      err_bap();
      delay(200);
      err_bap();
      delay(1000);
    }
}

void writeUint16(uint8_t* m, uint16_t value) {
    *(m) = value & 0xFF;
    *(m+1) = (value >> 8) & 0xFF;
}

uint16_t readUint16(uint8_t* m) {
    return *(m) | (*(m+1) << 8);
}

uint8_t* os_malloc(uint32_t size, uint16_t processID) {
    //Serial.println("os_malloc");
  // Start search.
  uint8_t* index = mem;
  // Search for an empty space.

    // Take 8 just for safety.
    uint8_t* l = mem+MEM_SIZE-SAFE_NUMBER;
    while (index < l) {
        uint16_t blockSize = readUint16(index);
        //Serial.print("Block size: ");
        //Serial.println(blockSize);
        // We know a block is free if the processID is 0.
        uint16_t getProcessID = readUint16(index+2);
        //Serial.print("getProcessID: ");
        //Serial.println(getProcessID);

        // TODO: Remove.
        debug_checkProcessExists(getProcessID, index);

        if (getProcessID == NO_PROCESS) {
            // Empty block found.
            // Check if there's enough space.
            if (index+HEADER_SIZE+size > l) {
                // Not enough space.
                //Serial.println("1");
                notEnoughMemory_exception();
                return 0;
            }

            // Check if there's enough space for a new block.
            // Or if the block size = 0 (a block size of 0 means the block
            // is at the tail of the memory.
            if (size <= blockSize || blockSize == 0) {

                // at this point we have found a block that is big enough
                // and can write our data.
                //Serial.print("Found block at ");
                //Serial.println(int(index+HEADER_SIZE));

                // Only set the block size if it's at the edge of memory.
                // Otherwise we're gonna be colliding into blocks in fron of us.
                if (blockSize == 0) writeUint16(index, size);
                // Set the process ID.
                writeUint16(index+2, processID);
                debug_addProcess(processID);
                // Return the address of the block.
                return (index+HEADER_SIZE);
            }
            else {
                //Serial.println("Not enough space for block");
            }
        }
        //Serial.print("Next block ");
        //Serial.println(blockSize+HEADER_SIZE);
        // Skip to next block.
        index += blockSize+HEADER_SIZE;
    }
    // No empty space found.
    //Serial.println("2");
    notEnoughMemory_exception();
}

// does malloc, but also clears the memory block with 0's
uint8_t* os_malloc_clean(uint32_t size, uint16_t processID) {
    uint8_t* addr = os_malloc(size, processID);
    // Clear the block
    for (int i = 0; i < size; i++) {
        addr[i] = 0;
    }
    return addr;
}

void os_free(uint8_t* addr) {
    // Check if the address is valid.
    if (addr < mem || addr > mem+MEM_SIZE) {
        Serial.println("ERR Invalid address\n");
        return;
    }

    // Get the block size.
    uint16_t blockSize = readUint16(addr-HEADER_SIZE);

    // Get the process ID.
    // uint16_t getProcessID = *(addr-HEADER_SIZE+2);
    // // Check if the process ID matches.
    // if (getProcessID != processID) {
    //     //Serial.println("ERR Process ID does not match\n");
    //     return;
    // }

    // Set the process ID to 0.
    writeUint16(addr-HEADER_SIZE+2, NO_PROCESS);

    // Check if the next block is also free.
    uint8_t* nextBlockIndex = addr+blockSize;
    uint16_t nextProcessID = *(nextBlockIndex+2);
    if (nextProcessID == NO_PROCESS) {
        // If a size of 0 is read, then simply set the size to 0.
        if (blockSize == 0) {
            writeUint16(addr-HEADER_SIZE, 0);
            return;
        }

        // Combine the blocks.
        uint16_t nextBlockSize = readUint16(nextBlockIndex);
        writeUint16(addr-HEADER_SIZE, blockSize+nextBlockSize+HEADER_SIZE);
    }
}

// Go through the memory blocks and clear any blocks that contain the process ID.
void os_clear_blocks(uint16_t processID) {
    uint8_t* index = mem;
    uint8_t* l = mem+MEM_SIZE-SAFE_NUMBER;
    while (index < l) {
        uint16_t blockSize = readUint16(index);
        uint16_t getProcessID = *(index+2);
        if (getProcessID == processID) {
            // Clear the block.
            // Keep the size.
            writeUint16(index+2, 0);
        }
        index += blockSize+HEADER_SIZE;
    }
}

// Sum up the number of used blocks, only counting blocks that have a process ID.
uint32_t memory_used() {
    uint8_t* index = mem;
    uint8_t* l = mem+MEM_SIZE-8;
    uint32_t used = 0;
    while (index < l) {
        uint16_t blockSize = readUint16(index);
        uint16_t getProcessID = *(index+2);
        if (getProcessID != NO_PROCESS) {
            used += blockSize+HEADER_SIZE;
        }
        index += blockSize+HEADER_SIZE;
    }
    // Technically we can't access more than what the safe number limits.
    used += SAFE_NUMBER;
    return used;
}

uint32_t memory_remaining() {
    return MEM_SIZE-memory_used();
}

uint32_t largest_free_block() {
    uint8_t* index = mem;
    uint8_t* l = mem+MEM_SIZE-8;
    uint32_t largest = 0;
    while (index < l) {
        uint16_t blockSize = readUint16(index);
        // If the blocksize == 0, then we're at the tail of memory blocks,
        // and the size would therefore be MEM_SIZE-index.
        if (blockSize == 0) {
            blockSize = MEM_SIZE-(index-mem);
        }
        uint16_t getProcessID = *(index+2);
        if (getProcessID == NO_PROCESS) {
            if (blockSize > largest) {
                largest = blockSize;
            }
        }
        index += blockSize+HEADER_SIZE;
    }
    return largest;
}

int will_fit(uint32_t size) {
    return (size+HEADER_SIZE < largest_free_block());
}






#endif
