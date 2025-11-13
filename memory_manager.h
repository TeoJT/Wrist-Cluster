#include <stdint.h>
#include <Arduino.h>

void memory_management_init();

// Allocates some memory in RAM and returns the pointer to that memory.
// In addition to how much memory you request, you must also provide a processID
// so your app memory can be cleared when you close it.
// If you use os_malloc in a loop, you MUST call the free function once you're done
// with your memory buffer otherwise a memory leak will occure, and your application
// will be forced closed.
// PLEASE NOTE the allocated memory block may contain leftover data from previous usage.
// If you need a clean block, either manually clean it before use or use os_malloc_clean instead.
uint8_t* os_malloc(uint32_t size, uint16_t processID);

// Same as os_malloc, but clears the data with 0's before returning the pointer to the memory block.
uint8_t* os_malloc_clean(uint32_t size, uint16_t processID);

// Releases used memory in your app. This must be called after you are finished with the memory
// block to prevent memory leaks. Memory is also automatically cleared when your app is closed.
//
// Unless your block is at the end of RAM, the free block
// will be left for other os_malloc functions to claim the space in this block of the same
// size or less. If the requested memory is larger, then the block cannot be used and a bigger
// block will be searched.
void os_free(uint8_t* addr);


// Clears any memory blocks that belong to a processID.
// This should ONLY be used to clear data in your OWN app
// or by use by the OS.
// NOTE: the OS clears your data automatically when calling so
// you do not need to call it before closing your app.
void os_clear_blocks(uint16_t processID);

// Returns total sum of free memory blocks.
// NOTE: This does not accurately represent how much space you have to store a buffer
// since a large buffer may not fit into any smaller free memory blocks.
// If you require that information, use largest_free_block() and will_fit() instead.
uint32_t memory_remaining();

// Returns the largest free block in memory. Useful to know if you have enough memory
// before declairing os_malloc.
uint32_t largest_free_block();

// Will check if a block of the specified size will fit in memory. Useful to know if you have enough memory
// before declairing os_malloc.
int will_fit(uint32_t size);

// You get the idea.
uint32_t memory_used();


