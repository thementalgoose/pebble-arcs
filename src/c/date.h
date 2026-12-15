#pragma once
#include <pebble.h>

void date_layer_create(Layer *root);
void date_layer_resize(GRect bounds);
void date_layer_update(struct tm *t);
void date_layer_update_battery(void);
void date_layer_apply_theme(void);
void date_layer_destroy(void);
