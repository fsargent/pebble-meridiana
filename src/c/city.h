#include "zones.h"

// Zero follows the watch. Presets use UTC transitions independent of the phone.
static int city_offset(int city, time_t now) {
  int hours = 0;
  for (unsigned i = 0; i < change_count[city - 1]; i++) {
    if (changes[city - 1][i].at > now)
      break;
    hours = changes[city - 1][i].hours;
  }
  return hours;
}
