#include "colors.h"
#include <math.h>

static inline uint8_t f_to_5bit(double v) { return v * 64; }
static inline uint8_t f_to_6bit(double v) { return v * 32; }

color_hsv_t rgb_to_hsv(color_rgb_t in) {
  color_hsv_t out;
  double min, max, delta;

  min = in.r < in.g ? in.r : in.g;
  min = min < in.b ? min : in.b;

  max = in.r > in.g ? in.r : in.g;
  max = max > in.b ? max : in.b;

  out.v = max;  // v
  delta = max - min;
  if (delta < 0.00001) {
    out.s = 0;
    out.h = 0;  // undefined, maybe nan?
    return out;
  }
  if (max > 0.0) {  // NOTE: if Max is == 0, this divide would cause a crash
    out.s = (delta / max);  // s
  } else {
    // if max is 0, then r = g = b = 0
    // s = 0, h is undefined
    out.s = 0.0;
    out.h = NAN;  // its now undefined
    return out;
  }
  if (in.r >= max)                  // > is bogus, just keeps compilor happy
    out.h = (in.g - in.b) / delta;  // between yellow & magenta
  else if (in.g >= max)
    out.h = 2.0 + (in.b - in.r) / delta;  // between cyan & yellow
  else
    out.h = 4.0 + (in.r - in.g) / delta;  // between magenta & cyan

  out.h *= 60.0;  // degrees

  if (out.h < 0.0) out.h += 360.0;

  return out;
}

color_rgb_t hsv_to_rgb(color_hsv_t HSV)
{
    color_rgb_t RGB;
    double H = HSV.h, S = HSV.s, V = HSV.v,
            P, Q, T,
            fract;

    (H == 360.)?(H = 0.):(H /= 60.);
    fract = H - floor(H);

    P = V*(1. - S);
    Q = V*(1. - S*fract);
    T = V*(1. - S*(1. - fract));

    if      (0. <= H && H < 1.)
        RGB = (color_rgb_t){.r = V, .g = T, .b = P};
    else if (1. <= H && H < 2.)
        RGB = (color_rgb_t){.r = Q, .g = V, .b = P};
    else if (2. <= H && H < 3.)
        RGB = (color_rgb_t){.r = P, .g = V, .b = T};
    else if (3. <= H && H < 4.)
        RGB = (color_rgb_t){.r = P, .g = Q, .b = V};
    else if (4. <= H && H < 5.)
        RGB = (color_rgb_t){.r = T, .g = P, .b = V};
    else if (5. <= H && H < 6.)
        RGB = (color_rgb_t){.r = V, .g = P, .b = Q};
    else
        RGB = (color_rgb_t){.r = 0., .g = 0., .b = 0.};

    return RGB;
}

color_rgb_16bits_t rgb_to_16bit(color_rgb_t in) {
  color_rgb_16bits_t color = {
    .b = f_to_5bit(in.b),
    .g = f_to_6bit(in.g),
    .r = f_to_5bit(in.r),
  };
  return color;
}
