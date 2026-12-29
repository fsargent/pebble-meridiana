// Angles in degrees. Approximate solar coordinates from days since J2000.
static float sine(float degrees) {
  return sin_lookup((int32_t)(degrees * (TRIG_MAX_ANGLE / 360.f))) / (float)TRIG_MAX_RATIO;
}
static float cosine(float degrees) { return sine(degrees + 90); }
static float wrap(float degrees) {
  float result = degrees - 360 * (int)(degrees / 360);
  return result < 0 ? result + 360 : result;
}

typedef struct {
  float angle, tangent;
  int zodiac;
  bool lit, night;
} Sun;
static Sun solar(time_t utc, float lat, float lon, float west) {
  float days = (utc - 946728000) / 86400.f;
  float mean = wrap(280.46f + .9856474f * days);
  float anomaly = wrap(357.528f + .9856003f * days);
  float lambda = wrap(mean + 1.915f * sine(anomaly) + .020f * sine(2 * anomaly));
  float correction = mean - lambda + 2.466f * sine(2 * lambda) - .053f * sine(4 * lambda);
  float h = wrap((utc % 86400) / 240.f + lon + correction) - 180;
  float sd = .39778f * sine(lambda);
  float cd = 1 - sd * sd;
  float estimate = (1 + cd) / 2;
  cd = (estimate + cd / estimate) / 2;
  float sl = sine(lat), cl = cosine(lat), meridian = cd * cosine(h);
  float height = sl * sd + cl * meridian;
  float wall = sl * meridian - cl * sd;
  float incidence = (lat < 0 ? -wall : wall) * cosine(west) + cd * sine(h) * sine(west);
  return (Sun){h, sd / cd, (int)(lambda / 30) % 12, height > 0 && incidence > 0, height <= 0};
}
