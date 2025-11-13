#include "flash.h"
#include "io.h"
#include "memory_manager.h"
#include "terminal.h"
#include <avr/pgmspace.h>
#include "process_manager.h"
#include "MyProcess.h"
#include "WCProcess.h"
#include "Watchface.h"


void os_setup();
void os_run();
