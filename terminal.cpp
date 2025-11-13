#include "drive_manager.h"
#include "flash.h"
#include "io.h"
#include "memory_manager.h"
#include <avr/pgmspace.h>

// Include guard
#ifndef C_TERMINAL
#define C_TERMINAL

#define TERMINAL_PROCESSID 59201

#define MAX_CMD_LENGTH 256

#define READ_STRING 1
#define READ_CMD 0


// A terminal for sending commands to the drive to execute each
// of the drive functions in file_utils.c, append.c, and write.c.

int writePos = 0;


void onLeft() {
    writePos -= 1;
    Serial.print(F("\nWRITE POS "));
    Serial.println(writePos);
    display_flash(writePos);
}

void onLeftHold() {
    writePos -= 256;
    Serial.print(F("\nWRITE POS "));
    Serial.println(writePos);
    display_flash(writePos);
}

void onRight() {
    writePos += 1;
    Serial.print(F("\nWRITE POS "));
    Serial.println(writePos);
    display_flash(writePos);
}

void onRightHold() {
    writePos += 256;
    Serial.print(F("\nWRITE POS "));
    Serial.println(writePos);
    display_flash(writePos);
}



char* command;
void setup_terminal() {
  command = (char*)os_malloc_clean(MAX_CMD_LENGTH, TERMINAL_PROCESSID);

  Serial.println(F("--- Drive Manager Terminal ---"));
}

// Take 2 char arrays and compare to see if they are the same without
// using strcmp
int cmp(char* s1, char* s2) {
    while (1) {
        if (*s1 != *s2) return 0;
        if (*s1 == '\0' && *s2 == '\0') return 1;
        s1++;
        s2++;
    }
}

// Scans until a space
void scan(char* cmd, bool readString) {
  // Clean
  for (int i = 0; i < MAX_CMD_LENGTH; i++) {
    cmd[i] = 0;    
  }


  int i = 0;
  char r = char(Serial.read());
  char terminateChar = ' ';
  
  if (readString && r == '"') {
    r = char(Serial.read());
    terminateChar = '"';
  }

  while (1) {
    if (r != 0 && r != terminateChar) cmd[i++] = r;
    else {
      i++;
      break;
    }
    if (i < MAX_CMD_LENGTH-1 && Serial.available() > 0) {
      r = char(Serial.read());
    }
    else break;
  }
  cmd[i-1] = 0;

  
  Serial.println(cmd);

  if (i == MAX_CMD_LENGTH-1) {
    Serial.print(F("Remember max length for command is "));
    Serial.print(MAX_CMD_LENGTH);
    Serial.println(F("!"));
  }
}

int strLen(char* s) {
    int i = 0;
    while (*s != '\0') {
        i++;
        s++;
    }
    return i;
}


// Convert a char array to a uint32_t
int toInt(char* s) {
    int num = 0;
    while (*s != '\0') {
        num *= 10;
        num += *s - '0';
        s++;
    }
    return num;
}

int readInt() {
  scan(command, READ_CMD);
  return toInt(command);
}

void terminal() {
    // int end = 0;
    // 
    // while (!end) { 
      if (Serial.available() > 0) {
        scan(command, READ_CMD);

        if (cmp(command, "file_create")) {
            // Serial.print("Enter a file name: ");

            int fileName = readInt();

            // Serial.print("Enter a string: ");
            // Read all input (including whitespaces) until closing quote

            scan(command, READ_STRING);
            int size = strLen(command);
            file_create(fileName, size, (uint8_t*)command);
        } else if (cmp(command, "file_open")) {
            // printf("Enter a file name: ");
            int fileName = readInt();
            file_open(fileName);
        } else if (cmp(command, "file_close")) {
            file_close();
        } else if (cmp(command, "file_next")) {
            uint8_t data = file_next();
            Serial.println(data);
        } else if (cmp(command, "file_write")) {
            // printf("Enter a string: ");
            // Read all input (including whitespaces) until closing quote
            // scanf(" \"%[^\"]\"", string);
            scan(command, READ_STRING); 
            file_write((uint8_t*)command, strLen(command));
        } else if (cmp(command, "file_append")) {
            // printf("Enter a string: ");
            Serial.println(F("Remember (chunksize, string) cus im lazy."));
            int chunkSize = readInt();

            // printf("Enter a chunk size: ");
            scan(command, READ_STRING);
            file_append((uint8_t*)command, strLen(command), chunkSize);
        } else if (cmp(command, "file_delete")) {
            // printf("Enter a file name: ");
            int fileName = readInt();
            file_delete(fileName);
        } 
        else if (cmp(command, "file_calcUsedSpace")) {
            Serial.print("Used space (before): ");
            Serial.println(file_getUsedSpace());
            
            file_calcUsedSpace();
            Serial.print("Used space (after): ");
            Serial.println(file_getUsedSpace());
        } 
        else if (cmp(command, "file_readAll")) {
            uint8_t* data = os_malloc(file_getTotalSize(), TERMINAL_PROCESSID);
            file_readAll(data);
            for (int i = 0; i < file_getTotalSize(); i++) {
              Serial.print(char(data[i]));
            }
            Serial.println();
            os_free(data);
        }
        else if (cmp(command, "forceShovel")) {
            toggleForceShovelAppendMethod();
            if (getForceShovelAppendMethodEnabled()) Serial.println(F("Force shovel method enabled"));
            else Serial.println(F("Force shovel method disabled"));
            
        }
        else if (cmp(command, "memory_remaining")) {
            Serial.print(F("Memory remaining: "));
            Serial.println(memory_remaining());
            
        } else if (cmp(command, "displayDrive")) {
            int exit = 0;
            Serial.println(F("--- Display mode ---"));
            Serial.println(F("A - Left   B - Right"));
            Serial.println(F("Hold to skip a chunk"));
            Serial.println(F("A+B to exit."));
            while (!exit) {
              if (button_A()) {
                onLeft();
              }
              else if (button_B()) {
                onRight();
              }
              else if (button_A_hold()) {
                onLeftHold();
              }
              else if (button_B_hold()) {
                onRightHold();
              }
              else if (button_AB()) {
                exit = 1;
              }
              noise_screen();
              io_run();
              delay(16);
            }
            Serial.println(F("exit"));
        }
        else if (cmp(command, "hello")) {
          Serial.println(F("Haiiiii :3"));
        }
        else if (cmp(command, "wipeDrive")) {
          while (Serial.available() > 0) {
            Serial.read();
          }
          Serial.println(F("WARNING: All your data will be gone forever (a very long time)!"));
          Serial.println(F("Proceed? y/n"));
          while (Serial.available() == 0) {
          }
          char response = Serial.read();
          if (response == 'y' || response == 'Y') {
            Serial.println(F("Wiping..."));
            uint8_t* zeroData = os_malloc_clean(4096, TERMINAL_PROCESSID);
            uint32_t l = get_drive_size()-8193;
            for (uint32_t i = 0; i < l; i+= 4096) {
              flash_write_auto(i, 4096, zeroData);
              int percent = int((float(i)/float(l))*100.0f);
              Serial.print(percent);
              Serial.println("%");          
              noise_screen();
            }
            Serial.println(F("Done!"));
          }
          else {
            Serial.println(F("Abort."));
          }
        }
        // else if (cmp(command, "exit")) {
        //     Serial.println("Bye.\n");
        //     end = 1;
        // } 
        else {
            Serial.println(F("Invalid command"));
        }
        Serial.print(F("$: "));
    }
}

#endif