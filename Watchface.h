#include <stdint.h>
#include "WCProcess.h"
#include "memory_manager.h"


#ifndef WATCHFACE_H
#define WATCHFACE_H

#define WATCHFACE_PROCESS 258

class Watchface : public WCProcess
{
    public:
        Watchface();
        void foregroundSetup() override;
        void foregroundProcess() override;
        int getRequestedSize() override;
        int getPID() override;

    private:
      uint32_t get_year();
      uint32_t get_month();
      uint32_t get_day();
      uint32_t get_hour();
      uint32_t get_minute();
      uint32_t get_second();
      int get_digit(int num, int n);
      uint32_t time_to_seconds(uint32_t year, uint32_t month, uint32_t day, uint32_t hour, uint32_t minute, uint32_t second);
      int digitsToInt(int32_t* arr, int size);
};

#endif
