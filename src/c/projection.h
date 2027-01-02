// Screen x runs right, y down from the polar pin. West is positive in both
// hemispheres. Reflection into dial coordinates happens once at the boundary.
typedef struct {
  float k, q, shear, slope, depth;
} Projection;
typedef struct {
  float x, y;
} Point;
static float root(float x) {
  if (x <= 0)
    return 0;
  union {
    float f;
    uint32_t i;
  } a = {.f = x};
  a.i = (a.i >> 1) + 0x1fc00000;
  float r = (a.f + x / a.f) * .5f;
  return (r + x / r) * .5f;
}
static float clamp(float x, float low, float high) { return x < low ? low : x > high ? high : x; }
static Projection projection(float lat, float west) {
  float s = sine(lat);
  float tilt = (lat < 0 ? -1 : 1) * sine(west) / cosine(west);
  if (s < 0)
    s = -s;
  float k = clamp(cosine(lat), .3f, 1);
  float q = clamp(k / clamp(s, .01f, 1), .65f, .96f);
  return (Projection){k, q, s * tilt, q * tilt, 90};
}
// A magnified chart around the current hour. Rotate the hour origin and
// rescale the pin distance so that ray(0, current declination) is (0,90).
static Projection focus(Projection g, float h, float tangent) {
  float turn = sine(h);
  g.k = 1.35f + .7f * g.k;
  g.shear = .34f * g.shear - .25f * turn;
  g.slope = .36f * g.slope + .16f * turn;
  g.q *= .78f;
  g.depth = 90 * (1 - g.q * tangent);
  return g;
}
// The noon and midnight scales share each hour line. Use the half pointing
// into the dial so a short winter day cannot hide the tip under the pin.
static bool midnight_scale(Projection g, float h) {
  return cosine(h) + g.shear * sine(h) < 0;
}
static int display_hour(int hour, bool twelve) {
  return twelve ? (hour + 11) % 12 + 1 : hour;
}
// The wall rotation changes both the hour ray and the equinox intersection.
// Limit long projections to the painted field, including the inscription margin.
static Point ray_len(Projection g, float h, float tangent, float *dist) {
  float sh = sine(h);
  float x = g.k * sh, y = cosine(h) + g.shear * sh;
  float len = root(x * x + y * y), dy = y / len;
  float limit = (90 * dy + root(736 + 8100 * dy * dy)) / len;
  if (y * limit > 164)
    limit = 164 / y;
  float denom = y + g.slope * x - g.q * tangent;
  float t = denom > 0 ? clamp(g.depth / denom, 0, limit) : limit;
  if (dist)
    *dist = len * t;
  return (Point){x * t, y * t};
}
static Point ray(Projection g, float h, float tangent) { return ray_len(g, h, tangent, NULL); }
// Invert the hour ray at fixed x to trace its declination conic.
static inline float season_y(Projection g, float x, float tangent) {
  float u = x / g.k, b = g.q * tangent, d = 1 - b * b;
  float a = g.depth - g.slope * x - g.shear * u;
  return g.shear * u + (a + b * root(a * a + d * u * u)) / d;
}
