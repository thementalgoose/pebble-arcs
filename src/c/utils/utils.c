#include <pebble.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "utils.h"

void str_to_upper(char *s) {
  if (!s) return;
  for (; *s; s++) {
    *s = toupper((unsigned char)*s);
  }
}

bool str_is_blank_or_placeholder(const char *s) {
  if (!s) return true;
  while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') {
    s++;
  }
  if (*s == '\0') return true;
  size_t len = strlen(s);
  while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                     s[len - 1] == '\n' || s[len - 1] == '\r')) {
    len--;
  }
  return len == 0 || (len == 1 && (s[0] == '-' || s[0] == '?'));
}

int percent_in_range(int value, int min_val, int max_val) {
  int range = max_val - min_val;
  if (range <= 0) return 0;
  int pct = (value - min_val) * 100 / range;
  if (pct < 0) return 0;
  if (pct > 100) return 100;
  return pct;
}

void format_compact_number(char *buf, size_t sz, int value, const char *suffix) {
  const char *suf = suffix ? suffix : "";
  if (value > 9999) {
    snprintf(buf, sz, "%dk%s", (value + 500) / 1000, suf);
  } else {
    snprintf(buf, sz, "%d%s", value, suf);
  }
}

bool persist_read_bool_default(uint32_t key, bool default_val) {
  return persist_exists(key) ? persist_read_bool(key) : default_val;
}

int persist_read_int_default(uint32_t key, int default_val) {
  return persist_exists(key) ? persist_read_int(key) : default_val;
}

int tuple_to_int(const Tuple *t) {
  if (!t) return 0;
  if (t->type == TUPLE_CSTRING) return atoi(t->value->cstring);
  switch (t->length) {
    case 1:  return (int)t->value->int8;
    case 2:  return (int)t->value->int16;
    default: return (int)t->value->int32;
  }
}
