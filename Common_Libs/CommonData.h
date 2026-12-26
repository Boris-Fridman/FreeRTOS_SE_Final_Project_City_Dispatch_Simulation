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

/* Internet information for sending and receiving call-events. */
#define HOST_NAME              "EventReceiver"        /* Server Host Name with which the DHCP Connection is recognized.                                          */
#define DESTIN_IP              "192.168.1.164"        /* Server IP address to which are sent the call messages.                                                  */
#define SERVER_IP              "127.0.0.1"            /* Server IP address to which are sent the call messages.                                                  */
#define SERVER_PORT             69 /*6969*/           /* Server port to which are sent the call messages.                                                        */
#define BUFFER_SIZE             1024                  /* The length in bytes, of the buffer pointed by the buf paramter that is used by the recvfrom() function. */

#define QUEUE_FILE_NAME        "EventQueue.dat"
#define QUEUE_SEM_NAME         "EventQueueSem.dat"

/* Delay limits between sending calls. */
#define MIN_EV_SND_DELAY 1                // Minimal delay for sending events ( in seconds )
#define MAX_EV_SND_DELAY 5                // Maximal delay for sending events ( in seconds )

/*The names and symbols of the services and events that are used for transfering event/service number to name and symbols for showning and logging reurired messages. */
extern char const *const events[]; /* Emergency events names and symbols. */
extern char const *const EmServSymbs[]; /* Emergency service symbols           */
extern char const *const EmServNames[]; /* Emergency service names             */

extern char const *const severities[];

/* Defines types of events and services. */
#ifndef __cplusplus
typedef
#endif
enum CallEvents_e
 {
	E_POLICE,
	E_FIRE_DEPARTMENT,
	E_AMBULANCE,
	E_MAINTENANCE,
// ..................
	E_NUM_EVENTS
 }
#ifndef __cplusplus
CallEvents_e
#endif
;

#ifndef __cplusplus
typedef
#endif
enum EventSeverity_e
 {
	E_CRITICAL,
	E_WARNING,
	E_NOTICE,
// ..................
	E_NUM_SEVERITIES
 }
#ifndef __cplusplus
EventSeverity_e
#endif
;

/* The call message structure sent via netwonk. */
#ifndef __cplusplus
typedef
#endif
struct CallEeventMess_s
 {
	uint32_t msgID;            // Message ID.      Is generally used as index.
	CallEvents_e event; // Call event type. Is used as type of emergency service that can be used as police, ambulance, fire or maintenance.
	EventSeverity_e severity;  // Event severity.
 }
#ifndef __cplusplus
CallEeventMess_s
#endif
;

#ifndef __cplusplus
typedef
#endif
enum Opcode_e
 {
	OP_RRQ = 1, // Read request
	OP_WRQ = 2, // Write request
	OP_DATA = 3, // Data packet
	OP_ACK = 4, // Acknowledgment
	OP_ERROR = 5  // Error code
 }
#ifndef __cplusplus
Opcode_e
#endif
;

/*======================================================================================================================*/

#ifdef __cplusplus
}
#endif

/*======================================================================================================================*/

#endif //  ____CommonData_h__

