

// Include the memory_manager
#include <stdint.h>
#include "WCProcess.h"
#include "memory_manager.h"
// Include the process_manager
#include "process_manager.h"

// Include guards
#ifndef process_manager_cpp
#define process_manager_cpp

#define MAX_PROCESSES 128


int processesSize = 0;
WCProcess* processes[MAX_PROCESSES];
WCProcess processes_mem[MAX_PROCESSES];


WCProcess* find_process(uint16_t processID) {
  for (int i = 0; i < MAX_PROCESSES; i++) {
    if (processes[i] != NULL) {
      if (processes[i]->getPID() == processID)
        return processes[i];
    }
  }
  Serial.print("WARNING couldn't find process ");
  Serial.println(processID);
}


void new_process(WCProcess* p) {
  // Create a process
  uint8_t* processBuffer = (uint8_t*)os_malloc_clean(p->getRequestedSize(), p->getPID());

  // Search for a free process slot
  int i = 0;
  while (i < MAX_PROCESSES) {
    if (processes[i] == NULL) {
      processes_mem[i] = *p;
      processes[i] = p;
      processesSize++;
      break;
    }
    i++;
  }

  // Assign the buffer to the process
  p->assignBuffer(processBuffer);

  p->foregroundSetup();
}

int run_foreground_process_manager() {
  for (int j = 0; j < MAX_PROCESSES; j++) {
    if (processes[j] != NULL) {
      processes[j]->foregroundProcess();
    }
  }
  

  return 0;
}

void run_background_process_manager() {
  for (int i = 0; i < MAX_PROCESSES; i++) {
    if (processes[i] != NULL) {
      processes[i]->backgroundProcess();
    }
  }
}

#endif