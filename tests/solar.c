#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#define TRIG_MAX_ANGLE 65536
#define TRIG_MAX_RATIO 65536
static int32_t sin_lookup(int32_t a) { return lround(sin(a * 2 * M_PI / 65536) * 65536); }
#include "../src/c/solar.h"
#include "../src/c/city.h"
#include "../src/c/projection.h"

int main(void) {
  assert(display_hour(0, true) == 12 && display_hour(12, true) == 12);
  assert(display_hour(16, true) == 4 && display_hour(16, false) == 16);
  assert(!midnight_scale(projection(51.51, 0), 64.75f)); // 16:19 solar
  assert(midnight_scale(projection(51.51, 0), 180));
  const time_t june = 1718971200, december = 1734782400; // 2024 solstices, noon UTC
  // A westward wall receives the afternoon Sun in either hemisphere.
  for (int side = -1; side <= 1; side += 2) {
    assert(solar(june + 4 * 3600, side * 46, 0, 45).lit);
    assert(!solar(june + 4 * 3600, side * 46, 0, -45).lit);
    assert(solar(june - 4 * 3600, side * 46, 0, -45).lit);
    assert(!solar(june - 4 * 3600, side * 46, 0, 45).lit);
  }
  assert(solar(june + 43200, 46, 0, 45).night);
  for (int lat = -90; lat <= 90; lat += 5)
    for (int wall = -45; wall <= 45; wall += 5) {
      Projection g = projection(lat, wall), mirror = projection(lat, -wall);
      for (int h = -180; h < 180; h += 5) {
        for (int j = -1; j <= 1; j++) {
          float t = j * .43355f;
          Point tip = midnight_scale(g, h) ? ray(g, h + 180, -t) : ray(g, h, t);
          assert(hypot(tip.x, tip.y) > 25);
          Projection z = focus(g, h, t);
          Point center = ray(z, 0, t);
          assert(fabs(center.x) < .01 && fabs(center.y - 90) < .01);
          assert(fabs(season_y(z, 0, t) - 90) < .01);
          Point before = ray(z, -1.25f, t), after = ray(z, 1.25f, t);
          assert(before.x < -2 && after.x > 2);
        }
        Point a = ray(g, h, .2), b = ray(mirror, -h, .2);
        assert(isfinite(a.x) && isfinite(a.y) && a.y <= 164.01);
        assert(fabs(a.x + b.x) < .1 && fabs(a.y - b.y) < .1);
        assert(a.x * a.x + (a.y - 90) * (a.y - 90) < 8840);
        if (a.y < 163.99 && a.x * a.x + (a.y - 90) * (a.y - 90) < 8835)
          assert(fabs(season_y(g, a.x, .2) - a.y) < .1);
      }
      Point midnight = ray(g, 0, 0);
      assert(fabs(midnight.x) < .01 && fabs(midnight.y - 90) < .01);
    }
  // Sydney local noon is 02:00 UTC in June, 01:00 UTC in December.
  assert(city_offset(3, june) == 10 && city_offset(3, december) == 11);
  Sun winter_au = solar(june - 10 * 3600, -33.87, 151.21, 0);
  Sun summer_au = solar(december - 11 * 3600, -33.87, 151.21, 0);
  assert(winter_au.lit && fabs(winter_au.angle - .73) < .2 && winter_au.tangent > 0);
  assert(summer_au.lit && fabs(summer_au.angle + 13.3) < .2 && summer_au.tangent < 0);
  assert(!solar(december + 3600, -33.87, 151.21, 0).lit);
  Sun summer = solar(june, 46.11, 8.29, 0);
  assert(summer.tangent > .433 && summer.tangent < .434);
  assert(solar(december, 46.11, 8.29, 0).tangent < -.433);
  assert(summer.lit && summer.zodiac == 3 && fabs(summer.angle - 7.8) < .2);
  assert(!solar(june + 43200, 46.11, 8.29, 0).lit);
  assert(!solar(june, 10, 0, 0).lit); // Sun behind a south-facing wall
  assert(solar(december, 10, 0, 0).lit);
  assert(!solar(december, 80, 0, 0).lit);
  assert(solar(december, -33.87, 0, 0).lit);
  assert(solar(december, 46.11, 0, 0).zodiac == 9);
}
