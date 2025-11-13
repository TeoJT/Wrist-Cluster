#include <Arduino.h>
#include <Adafruit_Microbit.h>
#include <nrf.h>
#include <MMA8653.h>



extern Adafruit_Microbit_Matrix display;

// Prepares the io. Must run once in a setup statement.
void io_init();

// Processing of io. Must run AFTER your main code in your loop.
void io_run();

bool a_down();
bool b_down();
bool touch_down();

// True for 1 frame when button is held for some time
bool button_A_hold();

// True for 1 frame when button is held for some time
bool button_B_hold();

// True for 1 frame when button A pressed then released.
bool button_A();

// True for 1 frame when button B pressed then released.
bool button_B();

bool button_touch();

// True for 1 frame when both A+B pressed
bool button_AB();

// Displays a screen of randomly placed flashing pixels and it looks cooool.
// Mainly used for debug to check if runtime has crashed or is still running
// (obviously if it's still animated it's still running.)
void noise_screen();

// Same as display.scroll except it does it without presenting a delay to the runtime i.e. it scrolls in the background.
void scrollAsync(char *string, bool freeWhenDone = false, uint32_t stepdelay = 100);

void bap();

void sleep(uint32_t sleep_duration_ms);
