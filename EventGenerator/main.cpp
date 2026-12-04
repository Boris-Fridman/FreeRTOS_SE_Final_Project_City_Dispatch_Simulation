#include <iostream>
#include <unistd.h>

#include "CommonData.h"




int main()
 {
  uint32_t newPeriod;
  CallEvents_e generated_event;  
  EventSeverity_e generated_severity;
  CallEeventMess_t Message;
  static uint32_t n = 0;
  srand(time(NULL));
  printf("Starting Evetn Generator.\n\r");   
  do
   {
    ++n;
    newPeriod = (MIN_EV_SND_DELAY + rand() % ((MAX_EV_SND_DELAY-MIN_EV_SND_DELAY)));   //  Finding new random period between 1000 - 5000 milliseconds.
    generated_event = (CallEvents_e)(rand() % E_NUM_EVENTS);
    generated_severity = (EventSeverity_e)(rand() % E_NUM_SEVERITIES);

    Message.msgID = n;
    Message.event = generated_event;
    Message.severity = generated_severity;
    printf("%5d: Calling %s. Inportance: %s.\n\r", Message.msgID, events[Message.event], severities[Message.severity]);

    sleep(newPeriod);

   } 
  while (1);
  
 }
