#include <pebble.h>
#include <@pblkit/pebble-fctx/fctx.h>
#include <@pblkit/pebble-frame-cache/frame_cache.h>
#include "solar.h"
#include "projection.h"
#include "city.h"
#include "glyphs.h"
#include "palettes.h"

// Only the selected mode is persisted. The active palette follows the Sun.
static int palette_mode, palette;
#define TONE(field) PBL_IF_COLOR_ELSE(palettes[palette].field, GColorBlack)
#define PAPER PBL_IF_COLOR_ELSE(palettes[palette].paper, GColorWhite)
#define INK TONE(ink)
#define RULE TONE(rule)
#define ACCENT TONE(accent)
#define GOLD TONE(sun)
static Window *window;
static Layer *face;
static struct {
  int32_t lat, lon;
} place = {4611, 829};
static bool curves = true, show_time = true;
static int city;
static FContext v;
static FrameCache *background;
static float sx, sy;
static Projection base_grid, grid;
static int wall, labels = 1;
static bool centered, twelve, civil;
static float dial_hour, target;
static int nearest;
static bool night_enabled = true;
static int side;
static bool in_focus = true, dirty_unfocused;

static void update_base_grid(void) {
  base_grid = projection(place.lat / 100.f, wall);
  side = place.lat < 0 ? -1 : 1;
}

static void invalidate(void) {
  frame_cache_destroy(background);
  background = NULL;
}
static FPoint pt(float x, float y) { return FPoint((130 + x) * sx, y * sy); }
static int weight(float w) { return (int)clamp(sx * w, PBL_IF_COLOR_ELSE(13, 17), 200); }
static void begin(GColor c) {
  fctx_set_fill_color(&v, c);
  fctx_begin_fill(&v);
}
static void finish(void) { fctx_end_fill(&v); }
static void disc(FPoint p, float radius, GColor color) {
  begin(color);
  fctx_plot_circle(&v, &p, (int)(radius * sx));
  finish();
}
static void stroke(FPoint a, FPoint b, float width, GColor color) {
  begin(color);
  fctx_draw_line(&v, a, b, weight(width), FCapRound);
  finish();
}
static void frame(float margin, float width, GColor color) {
  begin(color);
#ifdef PBL_ROUND
  fctx_draw_arc(&v, pt(0, 130), (130 - margin - width) * sx, (130 - margin) * sx, 0,
                TRIG_MAX_ANGLE);
#else
  for (int i = 0; i < 2; i++) {
    float m = margin + width * i;
    FRect rect = {pt(m - 130, m), {(260 - 2 * m) * sx, (260 - 2 * m) * sy}};
    fctx_draw_round_rect(&v, rect, (7 - i * width) * sx);
  }
#endif
  finish();
}

// Zodiac entries on the rising and falling halves of the declination cycle.
static const int8_t positions[][2] = {{-108, 0}, {-99, 42},   {-77, 76},  {-38, 100},
                                      {77, 76},  {99, 42},    {108, 0},   {98, -44},
                                      {72, -79}, {-38, -100}, {-72, -79}, {-98, -44}};
static void glyph(int n, FPoint p, float size, GColor color) {
  float unit = sx * size / 224;
#ifdef PBL_PLATFORM_APLITE
  size_t len = offsets[n + 1] - offsets[n];
  if (resource_load_byte_range(resource_get_handle(RESOURCE_ID_OUTLINES), offsets[n],
                               (uint8_t *)outline, len) != len)
    return;
  const int8_t *a = outline;
#else
  const int8_t *a = outline + offsets[n];
#endif
  begin(color);
  while (*a != 126) {
    bool start = true;
    while (*a != 127) {
      FPoint b = FPoint(p.x + a[0] * unit, p.y + a[1] * unit);
      if (start)
        fctx_move_to(&v, b);
      else
        fctx_line_to(&v, b);
      start = false;
      a += 2;
    }
    fctx_close_path(&v);
    a++;
  }
  finish();
}
static void symbol(int n, bool active) {
  int index = side > 0 ? n : (n + 6) % 12;
  FPoint p = pt(positions[index][0], 130 + positions[index][1]);
  glyph(n, p, active ? 22 : 19, active ? ACCENT : TONE(sign));
  if (active)
    disc(FPoint(p.x, p.y + 13 * sx), 1.8f, ACCENT);
}

static FPoint project(float h, float tangent) {
  Point p = ray(grid, h, tangent);
  return pt(p.x, 40 + p.y);
}
static void season(float tangent) {
  int half = weight(tangent == 0 ? 1.95f : 1.15f) / 2;
#ifdef PBL_COLOR
  // Keep the lighter curves continuous on 180px and 200px panels.
  if (half < 10 && sx < 14)
    half = 10;
#endif

  // A conic can enter and leave the visible area on either side of the pin.
  float inv_k = 1.f / grid.k;
  float b = grid.q * tangent;
  float d = 1.f - b * b;
  float inv_d = 1.f / d;
  FPoint path[49];
  int count = 0;
  for (int i = -23; i <= 24; i++) {
    float x = i * 4.f;
    float u = x * inv_k;
    float shear_u = grid.shear * u;
    float a = grid.depth - grid.slope * x - shear_u;
    float y = shear_u + (a + b * root(a * a + d * u * u)) * inv_d;
    bool inside = tangent >= 0 || y - shear_u >= (u < 0 ? -u : u) * .267949f;
    if (i <= 23 && inside && y >= 20 && y <= 164 && x * x + (y - 90) * (y - 90) <= 94 * 94) {
      path[count++] = pt(x, 40 + y);
      continue;
    }
    if (count > 1) {
      begin(tangent == 0 ? ACCENT : RULE);
      for (int j = 0; j < count; j++) {
        FPoint p = path[j];
        p.y -= half;
        if (j == 0)
          fctx_move_to(&v, p);
        else
          fctx_line_to(&v, p);
      }
      for (int j = count - 1; j >= 0; j--) {
        FPoint p = path[j];
        p.y += half;
        fctx_line_to(&v, p);
      }
      fctx_close_path(&v);
      finish();
    }
    count = 0;
  }
}
// Fixed-center mode uses a rolling window of solar hours. Classic mode keeps
// the noon reference and the stationary grid so the wall can stay cached.
static float chart_angle(int i, float fraction) {
  return centered ? side * (nearest + i + fraction - dial_hour) * 15 : (i + fraction) * 15;
}
static void time_scale(void) {
  int span = centered ? 3 : 5, divisions = centered ? 12 : 4;
  float tangent = centered ? target : 0;
  for (int i = -span * divisions; i <= span * divisions; i++) {
    bool major = i % divisions == 0;
    if (major && !centered)
      continue;
    int hour = i / divisions;
    float angle = chart_angle(hour, (i % divisions) / (float)divisions);
    float dist = 0;
    Point p = ray_len(grid, angle, tangent, &dist);
    float dy = p.y - 90;
    if (p.y < 26 || p.y > 159 || p.x * p.x + dy * dy > 8100 || dist <= 0)
      continue;
    float half = centered ? (major ? 7 : i % 3 ? 1.7f : 4.5f) : (i % 2 ? 2.5f : 4);
    float scale = half / dist;
    float dx = p.x * scale, d = p.y * scale;
    stroke(pt(p.x - dx, 40 + p.y - d), pt(p.x + dx, 40 + p.y + d),
           major               ? 1.9f
           : centered && i % 3 ? 1
                               : 1.35f,
           INK);
  }
}
static void pixel_digit(GContext *c, int digit, int left, int y) {
  static const uint8_t rows[][7] = {{14, 17, 17, 17, 17, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
                                    {14, 17, 1, 2, 4, 8, 31},     {30, 1, 1, 14, 1, 1, 30},
                                    {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},
                                    {6, 8, 16, 30, 17, 17, 14},   {31, 1, 2, 4, 8, 8, 8},
                                    {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12}};
  graphics_context_set_stroke_color(c, INK);
  for (int r = 0; r < 7; r++)
    for (int b = 0; b < 5; b++)
      if (rows[digit][r] & (16 >> b))
        graphics_draw_pixel(c, GPoint(left + b, y + r - 3));
}
static void hour_label(int n, float x, float y, bool night) {
  FPoint p = pt(x, y);
  begin(PAPER);
  FRect gap = {FPoint(p.x - 12 * sx, p.y - 7 * sy), {24 * sx, 14 * sy}};
  fctx_draw_round_rect(&v, gap, 2 * sx);
  finish();
  n = display_hour((n + 24) % 24, twelve);
  if (labels == 1 && sx < 10) {
    if (!twelve || n >= 10)
      pixel_digit(v.gctx, n / 10, p.x / 16 - 5, p.y / 16);
    pixel_digit(v.gctx, n % 10, p.x / 16 + (twelve && n < 10 ? -2 : 1), p.y / 16);
  } else if (labels == 1) {
    if (!twelve || n >= 10)
      glyph(23 + n / 10, FPoint(p.x - 5 * sx, p.y), 12, INK);
    glyph(23 + n % 10, twelve && n < 10 ? p : FPoint(p.x + 5 * sx, p.y), 12, INK);
  } else {
    static const char *roman[] = {"XII", "I",   "II",   "III", "IV", "V",
                                  "VI",  "VII", "VIII", "IX",  "X",  "XI"};
    const char *text = !centered && !night && n == 15   ? "XV"
                       : !centered && !night && n == 14 ? "XIV"
                                                        : roman[n % 12];
    int width = 0;
    for (const char *c = text; *c; c++)
      width += *c == 'I' ? 6 : 12;
    float unit = width > 24 ? 24.f / width : 1;
    float cursor = -width * .5f;
    for (const char *c = text; *c; c++) {
      int w = *c == 'I' ? 6 : 12;
      glyph(*c == 'I'   ? 13
            : *c == 'X' ? 21
                        : 22,
            FPoint(p.x + (cursor + w / 2) * unit * sx, p.y), 12 * unit, INK);
      cursor += w;
    }
  }
}
static void hours(bool night) {
  if (labels == 2)
    return;
  if (centered) {
    const int order[] = {0, -1, 1, -2, 2, -3, 3};
    float placed[7];
    int count = 0;
    for (int j = 0; j < 7; j++) {
      int i = order[j];
      Point p = ray(grid, chart_angle(i, 0), target);
      if (p.x * p.x + (p.y - 90) * (p.y - 90) > 87 * 87 || p.y < 51 || p.y > 137)
        continue;
      float x = p.x * (1 - 20 / p.y);
      bool clear = true;
      for (int a = 0; a < count; a++)
        if (x > placed[a] - 25 && x < placed[a] + 25)
          clear = false;
      if (!clear)
        continue;
      placed[count++] = x;
      hour_label(nearest + i, x, 20 + p.y, night);
    }
    return;
  }
  for (int i = -1; i <= 1; i++) {
    int hour = i * 3;
    Point anchor = ray(grid, side * hour * 15, -.43355f);
    Point end = ray(grid, side * hour * 15, .43355f);
    if (i && (anchor.y < 42 || end.y - anchor.y < 6)) {
      hour = i * 2;
      anchor = ray(grid, side * hour * 15, -.43355f);
    }
    float x = i ? side * i * clamp(side * i * anchor.x, 27, 72) : 0;
    hour_label((night ? 0 : 12) + hour, x, clamp(27 + anchor.y, 69, 132), night);
  }
}
static int local_minutes(time_t now) {
  time_t local = city ? now + city_offset(city, now) * 3600 : now;
  struct tm *t = city ? gmtime(&local) : localtime(&local);
  return t->tm_hour * 60 + t->tm_min;
}
static void clock_readout(GContext *c, int minutes) {
  int hour = display_hour(minutes / 60, twelve);
  int digits[] = {hour / 10, hour % 10, minutes / 10 % 6, minutes % 10};
  int first = twelve && hour < 10;
  if (twelve) {
    // Compact AM/PM suffix, also legible on 144px displays.
    static const uint16_t rows[][5] = {{0x112,0x1b5,0x157,0x115,0x115},
                                       {0x117,0x1b5,0x157,0x111,0x111}};
    const uint16_t *mark = rows[minutes >= 720];
    int scale = sx >= 16 ? 2 : 1;
    int x = pt(24, 232).x / 16, y = pt(24, 232).y / 16;
    graphics_context_set_fill_color(c, INK);
    for (int r = 0; r < 5; r++)
      for (int b = 0; b < 9; b++)
        if (mark[r] & (1 << b))
          graphics_fill_rect(c, GRect(x + b * scale, y + (r - 2) * scale - scale / 2, scale, scale), 0, GCornerNone);
  }
  if (sx < 10) {
    int x = pt(twelve ? (first ? -7 : -2) : 5, 232).x / 16, y = pt(5, 232).y / 16;
    graphics_context_set_stroke_color(c, INK);
    for (int i = first; i < 4; i++) {
      int left = x - 13 + 6 * i + (i >= 2 ? 4 : 0);
      pixel_digit(c, digits[i], left, y);
    }
    graphics_draw_pixel(c, GPoint(x, y - 1));
    graphics_draw_pixel(c, GPoint(x, y + 1));
    return;
  }
  const int x[] = {-14, -3, 12, 23};
  int shift = twelve ? (first ? -12 : -7) : 0;
  for (int i = first; i < 4; i++)
    glyph(23 + digits[i], pt(x[i] + shift, 232), 14, INK);
  disc(pt(4.5f + shift, 229), 1.3f, INK);
  disc(pt(4.5f + shift, 235), 1.3f, INK);
}
static void paint_grid(void) {
  int span = centered ? 3 : 5;
  for (int i = -span; i <= span; i++) {
    float angle = chart_angle(i, 0);
    FPoint a = project(angle, -.43355f), b = project(angle, .43355f);
    if (!fpoint_equal(&a, &b))
      stroke(a, b, (centered ? (nearest + i) % 12 : i) ? 1.1f : 1.65f, TONE(hour));
  }
  if (curves) {
    static const float season_tan[] = {-.433548f, -.366948f, -.202949f, 0.f,
                                       .202949f,  .366948f,  .433548f};
    for (int i = 0; i < 7; i++)
      season(season_tan[i]);
  }
  time_scale();
}
static void paint_wall(int active) {
  frame(3, 2.1f, TONE(trim));
  frame(8, 1, RULE);
  if (!centered)
    paint_grid();
  for (int i = 0; i < 12; i++)
    symbol(i, i == active);
  // SILENS LOQUOR, the last words of the wall inscription.
  if (sx < 10)
    return;
  const uint8_t letters[] = {12, 13, 14, 15, 16, 12, 14, 17, 18, 19, 17, 20};
  const int8_t x[] = {-46, -39, -32, -24, -16, -8, 5, 13, 22, 31, 40, 49};
  for (int i = 0; i < 12; i++)
    glyph(letters[i], pt(x[i], 214), 9.2f, TONE(sign));
}
// At five pixels tall the serif hairlines disappear on monochrome displays.
static void small_inscription(GContext *c) {
  static const uint8_t rows[][5] = {{7, 4, 7, 1, 7}, {7, 2, 2, 2, 7},   {4, 4, 4, 4, 7},
                                    {7, 4, 6, 4, 7}, {9, 13, 11, 9, 9}, {7, 5, 5, 5, 7},
                                    {7, 5, 5, 7, 1}, {5, 5, 5, 5, 7},   {6, 5, 6, 5, 5}};
  const int letters[] = {0, 1, 2, 3, 4, 0, 2, 5, 6, 7, 5, 8};
  int x = pt(0, 214).x / 16 - 26, y = pt(0, 214).y / 16 - 2;
  graphics_context_set_stroke_color(c, TONE(sign));
  for (int i = 0; i < 12; i++) {
    int w = letters[i] == 4 ? 4 : 3;
    if (i == 6)
      x += 3;
    for (int r = 0; r < 5; r++)
      for (int j = 0; j < w; j++)
        if (rows[letters[i]][r] & (1 << (w - j - 1)))
          graphics_draw_pixel(c, GPoint(x + j, y + r));
    x += w + 1;
  }
}
static void pin(bool lit) {
  FPoint center = pt(0, 40);
  if (lit) {
    begin(GOLD);
    for (int i = 0; i < 16; i++) {
      int a = i * 4096;
      fctx_move_to(&v, fpoint_polar(center, a - 1500, 8 * sx));
      fctx_line_to(&v, fpoint_polar(center, a, (i % 2 ? 14 : 21) * sx));
      fctx_line_to(&v, fpoint_polar(center, a + 1500, 8 * sx));
      fctx_close_path(&v);
    }
    finish();
    disc(center, 9.5f, TONE(trim));
    disc(center, 8, PBL_IF_COLOR_ELSE(GOLD, PAPER));
    disc(center, 3, GColorBlack);
  } else {
    disc(center, 12, INK);
    disc(pt(4, 37), 10.8f, PAPER);
    disc(pt(8, 37), 2, GOLD);
  }
}
static void draw(Layer *layer, GContext *c) {
  GRect bounds = layer_get_bounds(layer);
  sx = bounds.size.w * 16 / 260.f;
  sy = bounds.size.h * 16 / 260.f;
  grid = base_grid;
  time_t now = time(NULL);
  Sun sun = solar(now, place.lat / 100.f, place.lon / 100.f, wall);
  int active_palette = palette_mode == PALETTE_COUNT ? (sun.night ? 1 : 0) : palette_mode;
  if (palette != active_palette) {
    palette = active_palette;
    invalidate();
    window_set_background_color(window, PAPER);
  }
  bool night = night_enabled && sun.night;
  int minutes = local_minutes(now);
  dial_hour = civil ? minutes / 60.f : 12 + sun.angle / 15;
  float angle = side * (civil ? minutes / 4.f - 180 : sun.angle);
  bool reverse = (night || civil) && midnight_scale(grid, angle);
  if (reverse)
    angle += 180;
  bool lit = civil ? !sun.night : sun.lit;
  nearest = (int)(dial_hour + .5f);
  target = side * sun.tangent * (reverse ? -1 : 1);
  if (centered)
    grid = focus(grid, angle, target);
  static int cached = -1;
  if (cached != sun.zodiac || !frame_cache_draw(background, c)) {
    invalidate();
    graphics_context_set_fill_color(c, PAPER);
    graphics_fill_rect(c, bounds, 0, GCornerNone);
    if (!fctx_init_context(&v, c))
      return;
    paint_wall(sun.zodiac);
    fctx_deinit_context(&v);
    if (sx < 10)
      small_inscription(c);
    cached = sun.zodiac;
    // Cache the rim, zodiac and inscription even when the hour grid moves.
    // Reserve enough memory for the next vector context on small watches.
    background = frame_cache_create(c, PBL_IF_COLOR_ELSE(15000, 5000));
  }
  if (!fctx_init_context(&v, c))
    return;
  if (centered)
    paint_grid();
  if (night) {
    // Dashed extension of the visible hour line.
    FPoint start = pt(0, 40),
           tip = centered ? pt(0, 130) : project(angle, target);
    for (int j = 0; j < 12; j++) {
      FPoint a = FPoint(start.x + (tip.x - start.x) * j / 12, start.y + (tip.y - start.y) * j / 12);
      FPoint b = FPoint(start.x + (tip.x - start.x) * (2 * j + 1) / 24,
                        start.y + (tip.y - start.y) * (2 * j + 1) / 24);
      stroke(a, b, 2.2f, TONE(hand));
    }
    disc(tip, 4.5f, TONE(hand));
    disc(tip, 2.6f, PAPER);
  } else if (lit) {
    FPoint tip = centered ? pt(0, 130) : project(angle, target);
    stroke(pt(0, 40), tip, centered ? 1.7f : 4.2f, TONE(hand));
    disc(tip, centered ? 5.5f : 4.7f, TONE(hand));
    disc(tip, centered ? 3.2f : 2.3f, PBL_IF_COLOR_ELSE(GOLD, PAPER));
  }
  if (centered && !night && !lit) {
    disc(pt(0, 130), 4.5f, INK);
    disc(pt(0, 130), 2.6f, PAPER);
  }
  hours(reverse);
  pin(lit);
  if (show_time)
    clock_readout(c, minutes);
  fctx_deinit_context(&v);
}
static void receive(DictionaryIterator *it, void *context) {
  Tuple *lat = dict_find(it, MESSAGE_KEY_Latitude), *lon = dict_find(it, MESSAGE_KEY_Longitude);
  if (!lat || !lon)
    return;
  int32_t a = lat->value->int32, b = lon->value->int32;
  if (a < -9000 || a > 9000 || b < -18000 || b > 18000)
    return;
  Tuple *angle = dict_find(it, MESSAGE_KEY_Wall), *style = dict_find(it, MESSAGE_KEY_Labels);
  Tuple *theme = dict_find(it, MESSAGE_KEY_Palette);
  bool dirty = false;
  if (theme && theme->value->uint8 <= PALETTE_COUNT && palette_mode != theme->value->uint8) {
    palette_mode = theme->value->uint8;
    persist_write_int(9, palette_mode);
    dirty = true;
  }
  Tuple *mode = dict_find(it, MESSAGE_KEY_Centered);
  if (mode && centered != (mode->value->uint8 != 0)) {
    centered = mode->value->uint8 != 0;
    persist_write_bool(8, centered);
    invalidate();
    dirty = true;
  }
  Tuple *night = dict_find(it, MESSAGE_KEY_Night);
  if (angle && angle->value->int32 >= -45 && angle->value->int32 <= 45 &&
      wall != angle->value->int32) {
    wall = angle->value->int32;
    persist_write_int(5, wall);
    update_base_grid();
    invalidate();
    dirty = true;
  }
  if (style && style->value->uint8 <= 2 && labels != style->value->uint8) {
    labels = style->value->uint8;
    persist_write_int(6, labels);
    dirty = true;
  }
  if (night && night_enabled != (night->value->uint8 != 0)) {
    night_enabled = night->value->uint8 != 0;
    persist_write_bool(7, night_enabled);
    dirty = true;
  }
  Tuple *zone = dict_find(it, MESSAGE_KEY_City);
  if (zone && zone->value->uint8 <= 3 && city != zone->value->uint8) {
    city = zone->value->uint8;
    persist_write_int(3, city);
    dirty = true;
  }
  Tuple *format = dict_find(it, MESSAGE_KEY_Twelve);
  if (format && twelve != (format->value->uint8 != 0)) {
    twelve = format->value->uint8 != 0;
    persist_write_bool(10, twelve);
    dirty = true;
  }
  Tuple *basis = dict_find(it, MESSAGE_KEY_Civil);
  if (basis && civil != (basis->value->uint8 != 0)) {
    civil = basis->value->uint8 != 0;
    persist_write_bool(11, civil);
    dirty = true;
  }
  Tuple *clock = dict_find(it, MESSAGE_KEY_ShowTime);
  if (clock && show_time != (clock->value->uint8 != 0)) {
    show_time = clock->value->uint8 != 0;
    persist_write_bool(4, show_time);
    dirty = true;
  }
  Tuple *option = dict_find(it, MESSAGE_KEY_Curves);
  if (option && curves != (option->value->uint8 != 0)) {
    if (!centered)
      invalidate();
    curves = option->value->uint8 != 0;
    persist_write_bool(2, curves);
    dirty = true;
  }
  if (a != place.lat || b != place.lon) {
    invalidate();
    place.lat = a;
    place.lon = b;
    update_base_grid();
    persist_write_data(1, &place, sizeof(place));
    dirty = true;
  }
  if (dirty)
    layer_mark_dirty(face);
}
static void focus_changed(bool focused) {
  in_focus = focused;
  if (focused && dirty_unfocused) {
    dirty_unfocused = false;
    layer_mark_dirty(face);
  }
}
static void tick(struct tm *t, TimeUnits units) {
  if (in_focus)
    layer_mark_dirty(face);
  else
    dirty_unfocused = true;
  if (city == 0 && t->tm_min == 0 && t->tm_hour % 6 == 0 &&
      connection_service_peek_pebble_app_connection()) {
    DictionaryIterator *it;
    if (app_message_outbox_begin(&it) == APP_MSG_OK) {
      dict_write_uint8(it, MESSAGE_KEY_Refresh, 1);
      app_message_outbox_send();
    }
  }
}
int main(void) {
  palette_mode = persist_exists(9) ? persist_read_int(9) : PALETTE_COUNT;
  if (palette_mode < 0 || palette_mode > PALETTE_COUNT)
    palette_mode = PALETTE_COUNT;
  wall = persist_read_int(5);
  if (wall < -45 || wall > 45)
    wall = 0;
  if (persist_exists(6))
    labels = persist_read_int(6);
  if (labels < 0 || labels > 2)
    labels = 1;
  centered = persist_read_bool(8);
  twelve = persist_read_bool(10);
  civil = persist_read_bool(11);
#ifdef PBL_COLOR
  fctx_enable_aa_8x8(true);
#endif
  if (persist_exists(7))
    night_enabled = persist_read_bool(7);
  city = persist_read_int(3);
  if (city < 0 || city > 3)
    city = 0;
  if (persist_exists(4))
    show_time = persist_read_bool(4);
  if (persist_exists(2))
    curves = persist_read_bool(2);
  persist_read_data(1, &place, sizeof(place));
  update_base_grid();
  window = window_create();
  window_set_background_color(window, PAPER);
  face = window_get_root_layer(window);
  layer_set_update_proc(face, draw);
  window_stack_push(window, true);
  app_focus_service_subscribe_handlers((AppFocusHandlers){
      .did_focus = focus_changed,
      .will_focus = focus_changed,
  });
  app_message_register_inbox_received(receive);
  app_message_open(160, 32);
  tick_timer_service_subscribe(MINUTE_UNIT, tick);
  app_event_loop();
  tick_timer_service_unsubscribe();
  app_focus_service_unsubscribe();
  invalidate();
  window_destroy(window);
}
