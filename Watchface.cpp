


#include "Watchface.h"
#include "io.h"
#include <stdint.h>

#define unixTimeNow uintVar[0]
#define unixTimeBase uintVar[1]
#define millisStart uintVar[2]
#define digit intVar[3]
#define ptr_setTime uintVar[4]
#define ptr_monthDays uintVar[5]
#define ptr_totalDaysSinceMonth uintVar[6]
#define digitIndex intVar[7]
#define menu intVar[8]

#define MENU_SET_TIME 1
#define MENU_WATCHFACE 2

// hhmmddmm

Watchface::Watchface() {

}

// Convert year month day hour minute second to seconds since 1970
uint32_t Watchface::time_to_seconds(uint32_t year, uint32_t month, uint32_t day, uint32_t hour, uint32_t minute, uint32_t second) {
    uint32_t* totalDaysSinceMonth = toUIntPointer(ptr_totalDaysSinceMonth);
    uint32_t seconds = 0;
    seconds += second;
    seconds += minute*60;
    seconds += hour*60*60;
    seconds += day*60*60*24;
    seconds += totalDaysSinceMonth[month-1]*60*60*24;
    seconds += (year-1970)*60*60*24*365;
    // Leap year 
    if (year%4 == 0 && month > 1) {
        seconds += 60*60*24;
    }
    return seconds;
}

// Convert seconds since 1970 back to year month day hour minute second
uint32_t Watchface::get_year() {
    uint32_t year = 1970+(unixTimeNow/(60*60*24*365));
    
    return year;
}

uint32_t Watchface::get_month() {
    uint32_t* totalDaysSinceMonth = toUIntPointer(ptr_totalDaysSinceMonth);
    uint32_t year = get_year();
    uint32_t month = 0;
    uint32_t days = unixTimeNow/(60*60*24);
    days -= (year-1970)*365;
    if (year%4 == 0) {
        days--;
    }
    month = 12;
    for (int i = 11; i > -1; i--) {
        if (days-1 < totalDaysSinceMonth[i]) {
            month = i;
            break;
        }
    }
    return month;
}

uint32_t Watchface::get_day() {
    uint32_t* totalDaysSinceMonth = toUIntPointer(ptr_totalDaysSinceMonth);
    uint32_t year = get_year();
    uint32_t month = get_month();
    uint32_t days = unixTimeNow/(60*60*24);
    days -= (year-1970)*365;
    if (year%4 == 0) {
        days--;
    }
    days -= totalDaysSinceMonth[month-1];
    return days;
}

uint32_t Watchface::get_hour() {
    uint32_t hour = (unixTimeNow/(60*60))%24;
    return hour;
}

uint32_t Watchface::get_minute() {
    uint32_t minute = (unixTimeNow/60)%60;
    return minute;
}

uint32_t Watchface::get_second() {
    uint32_t second = unixTimeNow%60;
    return second;
}

const uint8_t
  plus_star[] =
  { B00100,
    B00100,
    B11111,
    B00100,
    B00100, };


int Watchface::get_digit(int num, int n) {
    if (num < 10 && n == 2) return 0;
    int d = 0;
    for (int i = 0; i < n; i++) {
        d = num%10;
        num /= 10;
    }
    return d;
}


// Convert an array of digits into one int
int Watchface::digitsToInt(int32_t* arr, int size) {
    int num = 0;
    for (int i = 0; i < size; i++) {
        num *= 10;
        num += arr[i];
    }
    return num;
}

void Watchface::foregroundProcess()
{  
    uint32_t* month_days = toUIntPointer(ptr_monthDays);
    uint32_t* totalDaysSinceMonth = toUIntPointer(ptr_totalDaysSinceMonth);
    int32_t* set_time = toIntPointer(ptr_setTime);

    // Note, switch doesn't seem to like (uintvar[8])
    int m = menu;
    switch (m) {
      case MENU_SET_TIME: {
      int max_digit = 9;
      

      switch (digitIndex) {
        case 1:
        max_digit = 2;  // hour (24-hour format).
        break;
        case 3:
        max_digit = 5;  // minute
        break;
        case 5:
        max_digit = 3;  // day
        break;
        case 6:
        if (set_time[5] == 3)
          max_digit = 1;
        break;
        case 7:
        max_digit = 1;
        break;
        case 8:
        if (set_time[7] == 1)
          max_digit = 2;
        break;
      }

      if (button_A()) {
        if (digit == 0) digit = max_digit;
        else digit--;
      }
      else if (button_B()) {
        if (digit == max_digit) digit = 0;
        else digit++;
      }
      else if (button_touch()) {
        bap();
        set_time[digitIndex-1] = digit;
        digitIndex++;
        digit = 0;
        int d = digitIndex;
        switch (d) {
          case 2:
          // hour 2
          // digit = get_digit(get_hour(), 2);
          break;
          case 3:
          // minute 1
          // digit = get_digit(get_minute(), 1);
          break;
          case 4:
          // minute 2
          // digit = get_digit(get_minute(), 2);
          break;
          case 5:
          // day 1
          // digit = get_digit(get_day(), 1);
          break;
          case 6:
          // day 1
          // digit = get_digit(get_day(), 2);
          break;
          case 7:
          // day 1
          // digit = get_digit(get_month(), 1);
          break;
          case 8:
          // day 1
          // digit = get_digit(get_month(), 2);
          break;
          case 9:
          menu = MENU_WATCHFACE;
          
          int hour = digitsToInt(set_time, 2);
          int minute = digitsToInt((set_time+2), 2);
          int day = digitsToInt((set_time+3), 2);
          int month = digitsToInt((set_time+4), 2);

          unixTimeBase = time_to_seconds(2023, month, day, hour, minute, 0);
          millisStart = millis();
          display.clear();
          break;
        }
      }
      display.print(digit);
      }
      break;
      case MENU_WATCHFACE: {   
      if (button_touch() || button_B_hold()) {
        // Calculate time.
        uint32_t secsSinceStart = int((millis()-millisStart)/1000);
        unixTimeNow = unixTimeBase+secsSinceStart;
        char* dt = (char*)os_malloc_clean(8, this->getPID());  // Display time
        int hour = get_hour();
        dt[1] = get_digit(hour,1)+'0';
        dt[0] = get_digit(hour,2)+'0';
        dt[2] = ':';
        int minute = get_minute();
        dt[4] = get_digit(minute,1)+'0';
        dt[3] = get_digit(minute,2)+'0';
        dt[5] = ':';
        int second = get_second();
        dt[7] = get_digit(second,1)+'0';
        dt[6] = get_digit(second,2)+'0';

        scrollAsync(dt, true, 110);      
      }
      else if (button_A()) {
        uint32_t mssg = p_malloc(128);
        cpyStr("HAIIIII", mssg); 
        scrollAsync((char*)mssg, true, 110);    

      }
      }
      break;
      default:
      break;
    }



    io_run();
}



int Watchface::getPID() {
  return WATCHFACE_PROCESS;
}

int Watchface::getRequestedSize() {
  return 20;
}

void Watchface::foregroundSetup() {
    // Print a counter
    ptr_setTime = p_malloc(8*4);
    ptr_monthDays = p_malloc(12*4);
    ptr_totalDaysSinceMonth = p_malloc(12*4);
    
    uint32_t* monthDays = toUIntPointer(ptr_monthDays);
    uint32_t* totalDaysSinceMonth = toUIntPointer(ptr_totalDaysSinceMonth);

    // TODO: Make an array assigner??
    uint32_t md[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    uint32_t tdsm[12] = {0,31,59,90,120,151,181,212,243,273,304,334};
    for (int i = 0; i < 12; i++) { 
      monthDays[i] = md[i];
      totalDaysSinceMonth[i] = tdsm[i];
    }

    menu = MENU_SET_TIME;
}


