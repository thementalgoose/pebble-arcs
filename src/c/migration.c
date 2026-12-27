#include <pebble.h>
#include "migration.h"
#include "constants.h"

#define CURRENT_SCHEMA_VERSION 2

void migration_run(void) {
  int version = persist_exists(PERSIST_KEY_SCHEMA_VERSION)
    ? persist_read_int(PERSIST_KEY_SCHEMA_VERSION)
    : 1;
  if (version >= CURRENT_SCHEMA_VERSION) return;

  // Clear legacy phone battery cache (0xFEF3)
  persist_delete(0xFEF3);

  // Clear legacy complication, display-plugin, and plugin-temp caches (0xFF00..0xFF44)
  for (uint32_t k = 0xFF00; k <= 0xFF44; k++) {
    persist_delete(k);
  }

  // Clear keys 10032..10034 which previously held PhoneBattery / Complication1_*
  // and are now occupied by AnimateIndicators / STANDALONE_BATTERY_INDICATOR / DOT_BATTERY_INDICATOR.
  for (uint32_t k = 10032; k <= 10034; k++) {
    persist_delete(k);
  }

  persist_write_int(PERSIST_KEY_SCHEMA_VERSION, CURRENT_SCHEMA_VERSION);
}
