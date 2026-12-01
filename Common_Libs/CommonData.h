
#ifndef ____CommonData_h__
#define ____CommonData_h__

/*======================================================================================================================*/

#ifdef __cplusplus
extern "C" {
#endif

/*======================================================================================================================*/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX(X, Y) ( (X) > (Y) ? (X) : (Y) )  // The macro returning the biggest from the two values.
#define MIN(X, Y) ( (X) < (Y) ? (X) : (Y) )  // The macro returning the smallest from the two values.



/*The names and symbols of the services and events that are used for transfering event/service number to name and symbols for showning and logging reurired messages. */
extern char const * const events[];       // Emergency events names and symbols.
extern char const * const EmServSymbs[];  // Emergency service symbols
extern char const * const EmServNames[];  // Emergency service names



/* Defines types of events and services. */
typedef enum
{
    E_POLICE,
    E_FIRE_DEPARTMENT,
    E_AMBULANCE,
 // ..................
    E_NUM_EVENTS
}CallEvents_e;



/* The call message structure sent via netwonk. */
typedef struct
{
  uint32_t msgID;       // Message ID. Is generally used as index.
  CallEvents_e event;   // Call event type. Is used as type of emergency service that can be used as police, ambulance, fire department or COVID (If implemmented).
}CallEeventMess_t;





/*======================================================================================================================*/

#ifdef __cplusplus
}
#endif

/*======================================================================================================================*/


#endif //  ____CommonData_h__

