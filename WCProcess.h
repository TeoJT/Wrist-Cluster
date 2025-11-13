
#include <stdint.h>

#ifndef WCProcess_h
#define WCProcess_h
#include "memory_manager.h"

class WCProcess {
    public:
        WCProcess();

        // These MUST be overridden!
        // Requested size for ints pointers etc. This does NOT include the size you
        // require when calling p_malloc!
        virtual int getRequestedSize();

        // ProcessID of your app. This must be a unique number to other applications!
        virtual int getPID();

        // These are optional for being overridden.
        virtual void backgroundSetup();
        virtual void foregroundSetup();
        virtual void backgroundProcess();
        virtual void foregroundProcess();
        virtual void close();

        // Don't override these unless absolutely necessary
        void assignBuffer(uint8_t* mem_alloc);
        bool isActive();
        void setSleepMode(bool r);
        bool requestedSleepMode();
        

    protected:
        // Buffer for your pointers and unsigned ints, allocated based on getRequestedSize().
        uint32_t* uintVar;
        // Buffer for your signed ints, allocated based on getRequestedSize().
        int* intVar;

        void cpyStr(const char* str, uint32_t addr);
        void printStr(uint32_t addr);
        uint32_t p_malloc(uint32_t size);
        void p_free(uint32_t addr);
        void requestSleepMode();
        int32_t* toIntPointer(uint32_t p);
        uint32_t* toUIntPointer(uint32_t p);
        uint32_t pointerToUInt(uint32_t* p);
};

#endif