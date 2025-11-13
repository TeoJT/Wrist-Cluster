
#include "WCProcess.h"

WCProcess* find_process(uint16_t processID);

bool is_open(uint16_t processID);

void new_process(WCProcess* p);

int run_foreground_process_manager();

void run_background_process_manager();

