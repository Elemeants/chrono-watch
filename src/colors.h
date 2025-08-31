#pragma once

#include <stdint.h>

typedef struct {
  double r;  // a fraction between 0 and 1
  double g;  // a fraction between 0 and 1
  double b;  // a fraction between 0 and 1
} color_rgb_t;

typedef struct {
  double h;  // angle in degrees
  double s;  // a fraction between 0 and 1
  double v;  // a fraction between 0 and 1
} color_hsv_t;

typedef struct {
  uint16_t r: 5;
  uint16_t g: 6;
  uint16_t b: 5;
} color_rgb_16bits_t;

color_hsv_t rgb_to_hsv(color_rgb_t in);
color_rgb_t hsv_to_rgb(color_hsv_t in);
color_rgb_16bits_t rgb_to_16bit(color_rgb_t in);
