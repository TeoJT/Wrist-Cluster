#include <stdint.h>
#include "WCProcess.h"
#include "memory_manager.h"

#ifndef MYPROCESS_H
#define MYPROCESS_H

class MyProcess : public WCProcess
{
    public:
        MyProcess();
        void foregroundSetup() override;
        void foregroundProcess() override;
        int getRequestedSize() override;
        int getPID() override;

};

#endif