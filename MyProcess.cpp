#include "MyProcess.h"
#include "io.h"
#include <stdint.h>

#define str uintVar[0]
#define currStir uintVar[4]
#define index uintVar[8]
#define scrltxt uintVar[12]
#define myVar uintVar[20]


int MyProcess::getPID() {
  return 257;
}

int MyProcess::getRequestedSize() {
  return 100;
}

MyProcess::MyProcess() {
    
}

void MyProcess::foregroundSetup() {
    // Print a counter
    str = p_malloc(12);
    currStir = p_malloc(12);
    cpyStr("Hello world", str);
    index = 0;
    scrltxt = p_malloc(150);
    cpyStr("There's no point in overanalysing this starfall.", scrltxt);
    // scrollAsync((char*)scrltxt, true, 100);

    myVar = p_malloc(6);
    
}

void MyProcess::foregroundProcess() {
    // Print a counter
    if (index < 12) {
        ((uint8_t*)currStir)[index] = ((uint8_t*)str)[index];
        index++;
    }
    // printStr(currStir);

    uint32_t* p = toUIntPointer(myVar);
    p[0] = 0;
    p[1] = 1;
    p[2] = 2;


    if (button_A()) {
      scrltxt = p_malloc(20);
      cpyStr("amongus", scrltxt);
      scrollAsync((char*)scrltxt, true, 100);
    }
    // sleep(20);
}