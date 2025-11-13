#include "os.h"

#ifndef OS_CPP
#define OS_CPP

#define SLEEP_MODE_INTERVAL 20

uint32_t backProcessesBefore;
bool sleepMode = false;
WCProcess* foreground_process;

const uint8_t
  wc_logo[] =
  { B00100,
    B00100,
    B11111,
    B00100,
    B00100, };

void begin_background_apps() {
  new_process(new MyProcess());
  new_process(new WCProcess());
  new_process(new Watchface());

  foreground_process = find_process(258);
}

void os_setup() {
  Serial.begin(115200);
  Serial.println("=== W R I S T    C L U S T E R ===");
  memory_management_init();
  init_flash();
  io_init();
  display.show(wc_logo);
  file_calcUsedSpace();
  setup_terminal();
  delay(300);
  display.clear();

  
  begin_background_apps();
  backProcessesBefore = millis();
}

void os_run() {
  terminal();

  if (sleepMode) {
    run_background_process_manager();
    sleep(SLEEP_MODE_INTERVAL);
  }
  else {
    if (millis() > backProcessesBefore) {
      backProcessesBefore = millis()+SLEEP_MODE_INTERVAL;
      run_background_process_manager();
    }
    foreground_process->foregroundProcess();
    if (foreground_process->requestedSleepMode()) {
      foreground_process->setSleepMode(false);
    }
  }
  io_run();
}

#endif
