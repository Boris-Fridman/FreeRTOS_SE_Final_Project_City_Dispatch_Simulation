
/*======================================================================================================================*/

#include "CommonData.h"

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#ifdef __cplusplus
#include <cstring>
#include <cmath>
#else
#include <string.h>
#include <math.h>
#endif

#include <sys/stat.h>
#include <sys/types.h>

#include <libgen.h>
#include <time.h>


#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(__linux__)  // For Linux
#include <dirent.h>
#include <unistd.h>
#include <errno.h>
#else  // For ARM
#endif


/*======================================================================================================================*/

/*The names and symbols of the services and events that are used for transfering event/service number to name and symbols for showning and logging reurired messages. */
char const * const events[] = {"🚓 - Police", "🚒 - Fire", "🚑 - Ambulance", "🔧🔨 - Maintenance", ""};  // Emergency events names and symbols.
char const * const EmServSymbs[] = {"🚓", "🚒", "🚑", "🔧🔨",""};                                                   // Emergency service symbols
char const * const EmServNames[] = {"Police", "Fire", "Ambulance", "Maintenance", ""};                   // Emergency service names

char const * const severities[] = {"Critical", "Warning", "Notice"};

/*======================================================================================================================*/

//  🚒🚓🚑  📞🕻🕼🕽🕾🕿🖀🖁🚒🚓🚑  🚐 🚨 🎇 ⚠ 💉 🦠 🩺 ⚕️ ⚠️ 💊  ⛍ ⛟  ⟁ 🚧 🛆 🛠 🔦🔧🔨🔩 🪝
