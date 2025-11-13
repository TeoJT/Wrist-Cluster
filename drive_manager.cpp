#include "memory_manager.h"
#include "flash.h"

#ifndef DRIVE_MANAGER_CPP
#define DRIVE_MANAGER_CPP
#define FILE_ATTRIB_SIZE 12
#define DRIVEMANAGER_PROCESSID 9345

#define TRUE 1
#define FALSE 0
#define SUCCESS 0
#define ERR_FILE_ALREADY_OPEN 2
#define ERR_FILE_NOT_OPEN 3
#define ERR_FILE_DOES_NOT_EXIST 4
#define ERR_END_OF_FILE 5

int usedSpace = 0;

int file_address = 0;
int file_name = 0;
int file_totalSize = 0;
int file_readableSize = 0;
int forceShovelAppendMethod = 0;

void toggleForceShovelAppendMethod() {
  forceShovelAppendMethod = !forceShovelAppendMethod;
}

int getForceShovelAppendMethodEnabled() {
  return forceShovelAppendMethod;
}

int file_getTotalSize() {
  if (file_name == 0) {
        Serial.println("ERROR No file open\n");
        return ERR_FILE_NOT_OPEN;
  }
  return file_totalSize;
}

int file_getReadableSize() {
  if (file_name == 0) {
        Serial.println("ERROR No file open\n");
        return ERR_FILE_NOT_OPEN;
  }
  return file_readableSize;
}

int file_getUsedSpace() {
  return usedSpace;
}


int file_findFile(uint32_t fileID) {
    // Search the contents of the drive for the file.
    int found = 0;
    uint32_t i = 0;
    while (!found) {
        // Read FileID, make sure it's not the same as our fileID
        uint32_t currentFileID = direct_get_word(i);
        if (currentFileID == fileID) {
            found = 1;
        }
        // If there's 0 or max 32 bit value in the fileID, then the file doesn't exist
        else if (currentFileID == 0 || currentFileID == 0xFFFFFFFF) {
            return -1;
        }
        else {
            // Next get the file length, use it to skip ahead
            uint32_t currentFileSize = direct_get_word(i+4);
            // Plus 12 bytes cause we have 3 attributes of the file
            i += currentFileSize+FILE_ATTRIB_SIZE;
        }
    }
    return i;
}

int readIndex = 0;

int file_available() {
    // Return true if there's still content to be read, false if not
    if (file_name == 0) {
        Serial.println("ERROR No file open\n");
        return ERR_FILE_NOT_OPEN;
    }

    return (readIndex < file_readableSize);
}

uint32_t file_nextWord() {
    if (file_name == 0) {
        Serial.println("ERROR No file open\n");
        return ERR_FILE_NOT_OPEN;
    }
    
    if (readIndex >= file_readableSize) {
        Serial.println("ERROR End of file\n");
        return ERR_END_OF_FILE;
    }

    uint32_t word = direct_get_word(file_address+FILE_ATTRIB_SIZE+readIndex);
    readIndex += 4;
    return word;
}

uint8_t file_next() {
    if (file_name == 0) {
        ("ERROR No file open\n");
        return ERR_FILE_NOT_OPEN;
    }
    
    if (readIndex >= file_readableSize) {
        Serial.println("ERROR End of file\n");
        return ERR_END_OF_FILE;
    }

    uint8_t byte = direct_get_byte(file_address+FILE_ATTRIB_SIZE+readIndex);
    readIndex++;
    return byte;
}

void file_readAll(uint8_t* data) {
    if (file_name == 0) {
        Serial.println("ERROR No file open\n");
        return;
    }

    // safe read
    int i = 0; 
    while (file_available()) {
        data[i++] = file_next();
    }
    // TODO: only for the c program here.
    // Add null terminator
    // data[i] = 0;
}

int file_exists(uint32_t fileID) {
    int addr = file_findFile(fileID);
    if (addr == -1) return 0;
    return 1;
}


int file_delete(uint32_t fileID) {
    int addr = file_findFile(fileID);
    if (addr == -1) return 0;

    int totalSize = direct_get_word(addr+4);

    // Now perform a process called shovelling.
    // That is, we load chunks of data at a time into a buffer
    // and move the data to the left.
    // TODO: we'd normally initialise a buffer of length PAGE_SIZE
    // Adding the total filesize in the end will essentially delete the file,
    // overwriting it with files in front.
    int takeItAddr = addr+totalSize+FILE_ATTRIB_SIZE;
    // TODO: if we're at the edge of the drive, shovel in a buncha
    // 0's instead.
    // printf("takeItAddr: %d\n", takeItAddr);
    int putItThereAddr = addr;
    // printf("putItThereAddr: %d\n", putItThereAddr);
    const int SHOVEL_SIZE = PAGE_SIZE;

    uint8_t* shovel = os_malloc(PAGE_SIZE, DRIVEMANAGER_PROCESSID);
    
    // Begin le shovellinggg
    while (takeItAddr <= usedSpace) {
        flash_read(takeItAddr, SHOVEL_SIZE, shovel);
        flash_write_auto(putItThereAddr, SHOVEL_SIZE, shovel);
        takeItAddr += SHOVEL_SIZE;
        putItThereAddr += SHOVEL_SIZE;
    }
    flash_read(takeItAddr, SHOVEL_SIZE, shovel);
    flash_write_auto(putItThereAddr, SHOVEL_SIZE, shovel);
    os_free(shovel);
    usedSpace -= totalSize+FILE_ATTRIB_SIZE;
}

void file_calcUsedSpace() {
    int used = 0;
    uint32_t i = 0;
    while (i < get_drive_size()) {
        uint32_t currentFileID = direct_get_word(i);
        if (currentFileID == 0 || currentFileID == 0xFFFFFFFF) {
            usedSpace = used;
            return;
        }
        else {
            // Next get the file length, use it to skip ahead
            uint32_t currentFileSize = direct_get_word(i+4);
            // Plus 12 bytes cause we have 3 attributes of the file
            i += currentFileSize+FILE_ATTRIB_SIZE;
            used += currentFileSize+FILE_ATTRIB_SIZE;
        }
    }
    Serial.print("usedSpace: ");
    Serial.println(used);
    usedSpace = used;
}

// Returns 1 if the file exists, 0 otherwise
int file_open(uint32_t fileID) {
    if (file_name != 0) {
        Serial.println("ERROR File already open");
        return ERR_FILE_ALREADY_OPEN;
    }

    int addr = file_findFile(fileID);
    if (addr == -1) {
        printf("ERROR file doesn't exist\n");
        return ERR_FILE_DOES_NOT_EXIST;
    }
    
    file_name = direct_get_word(addr);
    file_totalSize = direct_get_word(addr+4);
    file_readableSize = direct_get_word(addr+8);
    file_address = addr;
    readIndex = 0;
    // printf("name: %d, total: %d, readable: %d\n", file_name, file_totalSize, file_readableSize);
    return SUCCESS;
}

void file_close() {
    if (file_name == 0) {
        Serial.println("ERROR No file open");
        return;
    }
    update_flash();

    // file_calcUsedSpace();

    file_name = 0;
}


// We can think of the fileID as a filename
void file_create_customReadableSize(uint32_t fileID, uint32_t fileSize, uint32_t readableSize, uint8_t* data) {
    // Search the contents of the drive for free space.
    int found = 0;
    uint32_t addr = 0;
    while (!found) {
        // Read FileID, make sure it's not the same as our fileID
        uint32_t currentFileID = direct_get_word(addr);
        if (currentFileID == fileID) {
            Serial.print("ERROR FileID ");
            Serial.print(fileID);
            Serial.println(" already exists.");
            return;
        }
        // If there's 0 in the fileID, then we can use this space
        else if (currentFileID == 0x00000000 || currentFileID == 0xFFFFFFFF) {
            found = 1;
        }
        else {
            // Next get the file length, use it to skip ahead
            uint32_t currentFileSize = direct_get_word(addr+4);
            // Plus 3 bytes cause we have 3 attributes of the file
            addr += currentFileSize+FILE_ATTRIB_SIZE;
        }
    }


    // Now that we've found some space, we can write the file.
    // To avoid flash wear, write the file id, file size, and readable file size
    // in front of the data.
    // TODO: create new buffer here.
    
    // Write the file data to the drive
    if (addr > get_drive_size()) {
        Serial.print("ERROR Invalid address found ");
        Serial.println(addr);
        return;
    }

    write_word(addr, fileID);
    write_word(addr+4, fileSize);
    write_word(addr+8, readableSize);
    // printf("CREATE total: %d, readable: %d\n", fileSize, readableSize);
    // We use writebyte instead because that's safer and only writes the buffer
    // when we need to.
    for (int j = 0; j < fileSize; j++) {
        write_byte(addr+FILE_ATTRIB_SIZE+j, data[j]);
    }
    update_flash();
    usedSpace += fileSize+FILE_ATTRIB_SIZE;
}

void file_create(uint32_t fileID, uint32_t fileSize, uint8_t* data) {
    file_create_customReadableSize(fileID, fileSize, fileSize, data);
}


// Performs the shovelling technique to copy a file from one place
// to another.
int file_copy(uint32_t fileID, uint32_t newFileID) {
    int addr = file_findFile(fileID);
    if (addr == -1) return 0;

    int totalSize = direct_get_word(addr+4);
    int readableSize = direct_get_word(addr+8);

    // Check we have enough space
    if (usedSpace+totalSize+FILE_ATTRIB_SIZE > get_drive_size()) {
        Serial.println("ERROR Not enough space to copy file");
        return 0;
    }

    int copyBytesRemaining = totalSize+FILE_ATTRIB_SIZE;

    int start = usedSpace;

    // Perform the shovelling technique to load chunks of data at a time
    // from one location to another.
    int takeItAddr = addr;
    int putItThereAddr = start;

    int shovelSize = copyBytesRemaining;
    

    uint8_t* shovel = os_malloc(PAGE_SIZE, DRIVEMANAGER_PROCESSID);

    // Begin shovelling
    while (copyBytesRemaining > 0) {
        // Extra step, we only want to copy the amount of bytes remaining,
        // not the entire page if the remaining filesize doesn't take up
        // a whole page.
        shovelSize = copyBytesRemaining;
        if (shovelSize > PAGE_SIZE) shovelSize = PAGE_SIZE;
        copyBytesRemaining -= shovelSize;

        flash_read(takeItAddr, shovelSize, shovel);
        flash_write_auto(putItThereAddr, shovelSize, shovel);
        takeItAddr += shovelSize;
        putItThereAddr += shovelSize;
    }
    os_free(shovel);
    // Update the filename
    write_word(start, newFileID);
}



int useRAMCopyMethod(uint32_t size) {
    return (!forceShovelAppendMethod || will_fit(size));
}


void file_write(uint8_t *data, int size) {
    if (file_name == 0) {
        Serial.println("ERROR No file open\n");
        return;
    }
    // There are two basic sub-operations for writing:
    // 1- File has changed size (delete and re-create)
    // 2- File is the same size (overwrite)

    // 1- delete and re-create
    if (file_totalSize != size) {
        uint32_t fileID = file_name;
        file_close();
        // Delete the file
        file_delete(fileID);
        // Create the file
        file_create(fileID, size, data);
        file_open(fileID);
    }
    // 2- overwrite
    else {
        // Overwrite the file
        flash_write_auto(file_address+FILE_ATTRIB_SIZE, file_totalSize, data);
    }
}


void file_append(uint8_t *data, int size, int chunkSize) {
    if (file_name == 0) {
        Serial.println("ERROR No file open");
        return;
    }

    // For appending files we do the following:
    // Check size <= file_totalSize-file_readableSize
    // If not, delete and re-create with chunkSize added to totalSize
    // Reopen the file and append the data

    // First check if size is smaller than chunk size cus we're gonna wear out
    // flash big time if that's not the case
    if (size > chunkSize) {
        Serial.println("ERROR Append data too large for the chunk size");
        return;
    }
    
    int fileName = file_name;
    int readableSizeBefore = file_readableSize;

    // Check if size is smaller than the remaining space
    // Also, if the file is at the tail of the drive, don't bother expanding it.
    uint32_t nextFileName = direct_get_word(file_address+FILE_ATTRIB_SIZE+file_totalSize);
    int appendDirect = 0;
    if ((nextFileName == 0xFFFFFFFF || nextFileName == 0)) {
        appendDirect = 1;
    }
    if (size > file_totalSize-file_readableSize) {
        // printf("Append: expanding\n");
        if (appendDirect) {
            // Set a new totalSize
            file_totalSize += chunkSize;
            write_word(file_address+4, file_totalSize);
        }
        else {
            // TODO: add check for enough memory to hold olddata
            // TODO: maybe provide a shovelling technique if not enough memory...?
            // INSERT SPACE LEFT HERE.
            int oldSize = file_totalSize;

            // Default and preferred method:
            // Copy to RAM, delete old one, copy to new location.
            // Pros: less flashes and less temp storage required.
            // Cons: requires loads of RAM.
            if (useRAMCopyMethod(file_totalSize)) {
                uint8_t* oldData = os_malloc(file_totalSize, DRIVEMANAGER_PROCESSID);
                flash_read(file_address+FILE_ATTRIB_SIZE, file_totalSize, oldData);
                // Resize the file by deleting and re-creating it
                file_close();
                file_delete(fileName);
                file_create_customReadableSize(fileName, oldSize+chunkSize, readableSizeBefore, oldData);
                file_open(fileName);
            }
            // Alt method:
            // Perform shovelling technique to move the file to a new location
            // Used when file is too large or RAM is low.
            // Pros: less RAM required
            // Cons: More storage space required temporarily and unhealthy on 
            // the flash (performs loads of erase operations)
            else {
                printf("Shovelling\n");
                file_close();
                // Slight different filename since we want to be able to find it
                // with findFile.
                file_copy(fileName, fileName+1);
                file_delete(fileName);
                int newAddr = file_findFile(fileName+1);
                // Manually edit the name and totalSize
                // Put the name back to what it was before
                write_word(newAddr, fileName);
                // Set a new totalSize
                write_word(newAddr+4, oldSize+chunkSize);
                file_open(fileName);
            }
            readableSizeBefore = file_readableSize;
        }
        usedSpace += chunkSize;
    }

    // Set the readable size of the file
    uint32_t newReadableSize = readableSizeBefore+size;
    file_readableSize = newReadableSize;
    // Write the new size to the drive
    write_word(file_address+8, newReadableSize);

    // Write the data to the drive using the writeByte function for safety
    for (int i = 0; i < size; i++) {
        write_byte(file_address+FILE_ATTRIB_SIZE+readableSizeBefore+i, data[i]);
    }
}



#endif 
