#include "pico/stdlib.h"
#include <hardware/clocks.h>
#include <stdlib.h>
#include "hardware/pwm.h"
#include "hardware/dma.h"

#include <stdio.h>
#include <string.h>

#include "pins.h"
#include "core1.h"
#include "ringbuffer.h"



void parse_and_execute(char *input) {
  char c = *input;
  if (c=='-' || (c>='0' && c<='9')) {
    Ringbuffer::lock();
    while (Ringbuffer::full()) {
      Ringbuffer::unlock();
      sleep_us(1000);
      Ringbuffer::lock();
    } 

    
    *Ringbuffer::writeptr() = atoi(input);
    Ringbuffer::writeoffset ++;
    
    Ringbuffer::unlock();
    return;
  }
  
  char *cmd = strtok(input, " ");
  USB::sendtext(cmd);
  char *arg1p = strtok(0, " ");
  int arg1 = arg1p ? atoi(arg1p) : 0;
  if (strcmp(cmd, "pwm")==0)
    Core1::setMode(Core1::ModulationMode::PWM);
  else if (strcmp(cmd, "sdm")==0)
    Core1::setMode(Core1::ModulationMode::SDM);
  else if (strcmp(cmd, "sdpwm")==0)
    Core1::setMode(Core1::ModulationMode::SDPWM);
  else if (strcmp(cmd, "logk")==0) // log pwm period in units of base clock
    Core1::setPWMClock(arg1);
  else if (strcmp(cmd, "period")==0) // sample period in units of pwm period
    Core1::setPeriod(arg1);
  else if (strcmp(cmd, "over")==0) // oversampling factor
    Core1::setOver(arg1);
  else 
    USB::sendtext("Command?");
}


int main() {
  Ringbuffer::initialize();
  Core1::setPWMClock(5);
  Core1::setPeriod(62); // 48 kHz, approx
  Core1::setMode(Core1::ModulationMode::PWM);

  while (true) {
    if (USB::connected()) {
      char *input = USB::receivetext();
      if (input) {
        parse_and_execute(input);
      }
    }
  }
  return 0;
}
