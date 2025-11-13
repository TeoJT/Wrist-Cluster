#include "memory_manager.h"
#include "flash.h"

void toggleForceShovelAppendMethod();

int getForceShovelAppendMethodEnabled();

int file_findFile(uint32_t fileID);

int file_getTotalSize();
int file_getReadableSize();
int file_getUsedSpace();

int file_available();

uint32_t file_nextWord();

uint8_t file_next();

void file_readAll(uint8_t* data);

int file_exists(uint32_t fileID);

int file_delete(uint32_t fileID);

void file_calcUsedSpace();

int file_open(uint32_t fileID);

void file_close();

void file_create_customReadableSize(uint32_t fileID, uint32_t fileSize, uint32_t readableSize, uint8_t* data);

void file_create(uint32_t fileID, uint32_t fileSize, uint8_t* data);

int file_copy(uint32_t fileID, uint32_t newFileID);

void file_write(uint8_t *data, int size);

int useRAMCopyMethod(uint32_t size);

void file_append(uint8_t *data, int size, int chunkSize);

