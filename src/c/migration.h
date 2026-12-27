#pragma once

// One-time storage migration from pre-5-slot schema.
// Safe to delete once older installations have upgraded.
void migration_run(void);
