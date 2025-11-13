#include "WCProcess.h"
#include <stdint.h>


static bool reqSleepMode = false;

WCProcess::WCProcess() {

}

void WCProcess::assignBuffer(uint8_t* mem_alloc) {
    this->uintVar = (uint32_t*)mem_alloc;
    this->intVar = (int*)mem_alloc;
}


// Doesn't need to be specifically for how much memory 
// you need but the more memory you save the better.
int WCProcess::getRequestedSize() {
    return 1;
}

int WCProcess::getPID() {
    return 2351;
}

void WCProcess::foregroundSetup() {
}

void WCProcess::foregroundProcess() {
}

void WCProcess::backgroundSetup() {
}

void WCProcess::backgroundProcess() {
}

bool WCProcess::isActive() {
    return (uintVar != NULL && intVar != NULL);
}

void WCProcess::cpyStr(const char* str, uint32_t address) {
    int i = 0;
    uint8_t* addr = (uint8_t*)address;
    while (str[i] != '\0') {
        addr[i] = str[i];
        i++;
    }
    addr[i] = '\0';
}

void WCProcess::printStr(uint32_t address) {
    int i = 0;
    uint8_t* addr = (uint8_t*)address;
    while (addr[i] != '\0') {
        Serial.print(char(addr[i]));
        i++;
    }
    Serial.println();
}

void WCProcess::close() {
    os_free((uint8_t*)uintVar);
    os_clear_blocks(this->getPID());
    uintVar = NULL;
    intVar = NULL;
}

uint32_t WCProcess::p_malloc(uint32_t size) {
  return (uint32_t)reinterpret_cast<uintptr_t>(os_malloc(size, this->getPID()));
}

uint32_t WCProcess::pointerToUInt(uint32_t* p) {
  return (uint32_t)reinterpret_cast<uintptr_t>(p);
}

uint32_t* WCProcess::toUIntPointer(uint32_t p) {
  return (uint32_t*)p;
}

int32_t* WCProcess::toIntPointer(uint32_t p) {
  return (int32_t*)p;
}

void WCProcess::p_free(uint32_t addr) {
  os_free((uint8_t*)addr);
}

void WCProcess::requestSleepMode() {
  reqSleepMode = true;
}

void WCProcess::setSleepMode(bool r) {
  reqSleepMode = r;
}

bool WCProcess::requestedSleepMode() {
  return reqSleepMode;
}