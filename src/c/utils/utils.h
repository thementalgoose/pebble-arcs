#pragma once
#include <pebble.h>

// Convert a NUL-terminated ASCII string to uppercase in place.
void str_to_upper(char *s);

// Returns true if s is NULL, empty, whitespace-only, or a single "-" / "?" placeholder.
bool str_is_blank_or_placeholder(const char *s);

// Map value within [min_val, max_val] to an integer percentage [0, 100].
int percent_in_range(int value, int min_val, int max_val);

// Format an integer with compact "k" rounding when > 9999, plus an optional suffix.
void format_compact_number(char *buf, size_t sz, int value, const char *suffix);

// Read a persisted bool/int or return default_val if the key does not exist.
bool persist_read_bool_default(uint32_t key, bool default_val);
int persist_read_int_default(uint32_t key, int default_val);

// Parse an AppMessage Tuple (CSTRING or signed int8/int16/int32) as int.
int tuple_to_int(const Tuple *t);
