#include <Arduino.h>
#include <Adafruit_Microbit.h>
#include <Adafruit_GFX.h>
#include <nrf.h>
#include <nrf_delay.h>
#include <MMA8653.h>
#include "memory_manager.h"

#ifndef IO_CPP
#define IO_CPP

#define A_DOWN (!digitalRead(BUTTON_A))
#define B_DOWN (!digitalRead(BUTTON_B))
#define TOUCH_DOWN touchDown;


#define BUTTON_HOLD_NONE 0
#define BUTTON_HOLD_EXPIRED 1
#define BUTTON_HOLD_A 2
#define BUTTON_HOLD_B 3
#define BUTTON_HOLD_DURATION 30

// Complex timer stuff for power efficient sleep()
#define LOW_LEVEL_TIMER NRF_RTC0
#define LOW_LEVEL_RTC RTC0_IRQn 

// NOTES ABOUT OUR TONE FUNCTION:
// TIMER2 clock is 1Mhz, microbit adafruit library performs full screen refresh at 200hz (one row every 1000 clock cycles)
// and if we want a rate of 20000hz, then we can set the NRF_TIMER2->CC[0] to be 50,
// while executing the screen code every 20 cycles.


MMA8653 accel = MMA8653();

Adafruit_Microbit_Matrix display;

const int BUTTON_A = 5;
const int BUTTON_B = 11;
const int BUTTON_TOUCH = 26;
const int BUTTON_AB = 511; //doesnt matter.
const int SPEAKER_PIN = 27;

int holdButtonStatus = 0;
int holdButtonTime = 0;
int pressed = 0;
char* asyncscr_text;
int asyncscr_i = 0;
bool asyncscr_enabled = false;
bool asyncscr_freewhendone = false;
uint32_t asyncscr_before = 0;
uint32_t asyncscr_step = 150;


#define TOUCH_SENSOR_SAMPLE_PERIOD 20
#define TOUCH_SENSOR_COOLDOWN_PERIOD 50

uint32_t touchSampleBefore = 0;
bool touchDown = 0;


void bap() {
  pinMode(SPEAKER_PIN, OUTPUT);
  analogWrite(SPEAKER_PIN, 1024);
  delay(1);
  analogWrite(SPEAKER_PIN, 0);
  delay(1);
  analogWrite(SPEAKER_PIN, 1024);
  delay(1);
  analogWrite(SPEAKER_PIN, 0);
}


void run_scrollAsync() {
  if (asyncscr_enabled && millis() > asyncscr_before) {
    display.setFont(&TomThumb);
    display.setTextWrap(false);
    display.setTextColor(LED_ON);

    if (asyncscr_i > (((int16_t)strlen(asyncscr_text) - 1) * -5)) {
      display.setCursor(asyncscr_i, 5);
      display.clear();
      display.Adafruit_GFX::print(asyncscr_text);
      asyncscr_i--;
      asyncscr_before = millis()+asyncscr_step;
    }
    else {
      asyncscr_enabled = false;
      if (asyncscr_freewhendone) os_free((uint8_t*)asyncscr_text);
    }
  }
}

void scrollAsync(char *string, bool freeWhenDone, uint32_t stepdelay) {
  // If there's a scroll that's still enabled, we need to free to avoid memory leaks
  if (asyncscr_enabled) {
    if (asyncscr_freewhendone) os_free((uint8_t*)asyncscr_text);
  }
  asyncscr_text = string;
  asyncscr_step = stepdelay;
  asyncscr_enabled = true;
  asyncscr_i = 5;
  asyncscr_before = millis();
  asyncscr_freewhendone = freeWhenDone;
}


// This took me bloody ages to figure out.
void sleep_lowLevel(uint32_t durationMs) {
  // Disable interrupts to ensure a clean sleep
  __disable_irq();
  NRF_TIMER2->TASKS_STOP = 1;

  LOW_LEVEL_TIMER->TASKS_CLEAR = 1;

  int channel = 0;
  uint32_t saveCompare  = LOW_LEVEL_TIMER->CC[channel];
  uint32_t saveIntenset = LOW_LEVEL_TIMER->INTENSET;
  NVIC_ClearPendingIRQ(LOW_LEVEL_RTC);


  // LOW_LEVEL_TIMER->INTENCLR = LOW_LEVEL_TIMER->INTENSET;
  uint32_t t = (durationMs * 32);
  LOW_LEVEL_TIMER->CC[channel] = t; // Convert milliseconds to RTC ticks
  LOW_LEVEL_TIMER->EVENTS_COMPARE[channel] = 0;

  LOW_LEVEL_TIMER->INTENSET = (1 << channel) << 16UL;

  LOW_LEVEL_TIMER->TASKS_START = 1;
  LOW_LEVEL_TIMER->TASKS_STOP = 0;
  NVIC_EnableIRQ(LOW_LEVEL_RTC);
  NVIC_SetPriority(LOW_LEVEL_RTC, 18329047);

  __WFI();

  NVIC_DisableIRQ(LOW_LEVEL_RTC);
  NVIC_SetPriority(LOW_LEVEL_RTC, 0);
  LOW_LEVEL_TIMER->INTENCLR = (1 << channel) << 16UL;
  // LOW_LEVEL_TIMER->INTENCLR = LOW_LEVEL_TIMER->INTENSET;
  LOW_LEVEL_TIMER->TASKS_STOP = 1;

  // Reset the RTC1 counter value to 0
  LOW_LEVEL_TIMER->TASKS_CLEAR = 1;
  
  LOW_LEVEL_TIMER->INTENSET = saveIntenset;
  
  NRF_TIMER2->TASKS_START = 1;

  __enable_irq();
}

// Power efficient sleep.
// Stops operation on the device for a specified amount of time.
void sleep(uint32_t durationMs) {
  sleep_lowLevel(durationMs);
  // Restart the display.
  display.begin();
}




int getTouchSample()
{
    // Drain pin to remove any charge before sampling
    pinMode(BUTTON_TOUCH, OUTPUT);
    digitalWrite(BUTTON_TOUCH, LOW);

    // Wait for any charge to drain.
    // TODO: minimise this value.
    delay(1);

    // raise the drive pin, and start testing the receiver pins...
    digitalWrite(BUTTON_TOUCH, HIGH);
    pinMode(BUTTON_TOUCH, INPUT);

    int untouched = true;
    for (int i = 0; i < 1000; i++) {
      untouched &= digitalRead(BUTTON_TOUCH);
    }

    return !untouched;
}


void io_init() {
    pinMode(BUTTON_A, INPUT);  
    pinMode(BUTTON_B, INPUT);
    pinMode(SPEAKER_PIN, OUTPUT);
    display.begin();
    display.fillScreen(LED_ON);

    display.fillScreen(LED_OFF);
}

bool a_down() {
  pinMode(BUTTON_A, INPUT); 
  return A_DOWN;
}

bool b_down() {
  pinMode(BUTTON_B, INPUT); 
  return B_DOWN;
}

bool touch_down() {
  return TOUCH_DOWN;
}

void process_sound() {
  
  analogWrite(SPEAKER_PIN, 0);
}


void io_run() {
    if (!a_down() && !b_down() && !touch_down()) {
      holdButtonTime = 0;
      holdButtonStatus = BUTTON_HOLD_NONE;
    }
    
    if (millis() > touchSampleBefore) {
      if (getTouchSample()) {
        touchDown = true; 
        touchSampleBefore = millis()+TOUCH_SENSOR_COOLDOWN_PERIOD;
      }
      else {
        touchDown = false;
        touchSampleBefore = millis()+TOUCH_SENSOR_SAMPLE_PERIOD;
      }
      // Touch sensor sampling code here.
    }

    // Run the async text display
    run_scrollAsync();
}

bool button_A_hold() {
  if (holdButtonStatus == BUTTON_HOLD_A) holdButtonStatus == BUTTON_HOLD_EXPIRED;
  if (a_down() && holdButtonStatus != BUTTON_HOLD_EXPIRED) {
    holdButtonTime++;
    if (holdButtonTime > BUTTON_HOLD_DURATION && holdButtonStatus == BUTTON_HOLD_NONE) {
      holdButtonStatus = BUTTON_HOLD_A;
      return true;
    }
  }
  return false;
}
bool button_B_hold() {
  if (holdButtonStatus == BUTTON_HOLD_B) holdButtonStatus == BUTTON_HOLD_EXPIRED;
  if (b_down() && holdButtonStatus != BUTTON_HOLD_EXPIRED) {
    holdButtonTime++;
    if (holdButtonTime > BUTTON_HOLD_DURATION && holdButtonStatus == BUTTON_HOLD_NONE) {
      holdButtonStatus = BUTTON_HOLD_B;
      return true;
    }
  }
  return false;
}



bool button_A() {
  // Not pressed and pressed is still true
  if (!a_down() && pressed == BUTTON_A && holdButtonStatus == BUTTON_HOLD_NONE) {
    pressed = 0;
    return true;
  }
  if (a_down() && !pressed) {
      pressed = BUTTON_A;
  }
  return false;
}
bool button_B() {
  // Not pressed and pressed is still true
  if (!b_down() && pressed == BUTTON_B && holdButtonStatus == BUTTON_HOLD_NONE) {
    pressed = 0;
    return true;
  }
  if (b_down() && pressed == 0) {
      pressed = BUTTON_B;
  }
  return false;
}
bool button_AB() {
  if ((!a_down() || !b_down()) && pressed == BUTTON_AB) {
    return true;
  }
  if (a_down() && b_down()) {
    holdButtonTime = 0;
    if (pressed != BUTTON_AB) {
      pressed = BUTTON_AB;
    }
  }
  return false;
}
bool button_touch() {
  // Not pressed and pressed is still true
  if (!touch_down() && pressed == BUTTON_TOUCH && holdButtonStatus == BUTTON_HOLD_NONE) {
    pressed = 0;
    return true;
  }
  if (touch_down() && pressed == 0) {
      pressed = BUTTON_TOUCH;
  }
  return false;
}

void noise_screen() {
    display.drawPixel(random(0, 5), random(0, 5), random(0, 2));
}

#endif