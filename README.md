# Meridiana

A Pebble watch face inspired by the painted wall sundials of Domodossola, Italy. Meridiana calculates the Sun’s position for your location and draws a shadow across a calendar of zodiac curves.

<p align="center">
  <img src="screenshots/gabbro.png" width="215" alt="Fresco on Pebble Round 2">
  <img src="screenshots/midnight.png" width="215" alt="Midnight on Pebble Round 2">
  <img src="screenshots/lagoon.png" width="215" alt="Lagoon on Pebble Round 2">
</p>

**[Download Meridiana](https://github.com/fsargent/pebble-meridiana/releases/latest/download/meridiana.pbw)** · **[Download the interactive preview](https://github.com/fsargent/pebble-meridiana/releases/latest/download/preview.html)**

Open the PBW in the Pebble companion app, then open the watch face’s settings to customise the dial. To try it without a watch, download the HTML preview and open it in a browser. It runs offline.

One package supports Pebble Classic and Steel, Time and Time Steel, Time Round, Pebble 2, 2 Duo, Time 2 and Round 2.

## Dial colours

Choose a swatch below the watch preview and save to apply it. **Auto** is the default. It switches between Fresco at sunrise and Midnight at sunset for the selected location. The watch checks the Sun each minute, even with the night shadow off or Civil time selected. Use **Play a day** to preview both transitions.

**Fresco** uses white plaster, graphite signs, ochre trim and a brick-red equinox. **Midnight** uses black, silver and amber. **Lagoon** pairs deep teal with pale mint and gold. The equinox line and the Sun’s current zodiac sign share an accent colour. Monochrome watches use black and white.

## Choosing a projection

The watch starts in **Wall sundial** mode. The shadow moves across the stationary grid, with quarter-hour marks along the equinox line. In the companion settings, choose **Fixed center** to magnify the hours around the selected dial time. The seasonal grid changes shape and moves beneath a stationary center mark. Short ticks show five minutes, longer ticks show quarter hours, and the longest ticks mark the hours. The watch updates once per minute.

The standalone preview opens in Fixed center. Choose **Play a day** to cycle through all 24 hours of the selected date in 36 seconds. The preview controls do not change the watch.

## Reading the wall

**Dial time** defaults to Solar, which follows apparent solar time. Choose Civil to align the pointer, ticks and labels with the local clock, including daylight saving. Civil mode keeps the pointer visible in daytime shade. Sunrise and sunset still depend on the Sun.

**Time format** defaults to 24-hour. Choose 12-hour for hour labels from 1 to 12 and a local clock with AM or PM.

The solid shadow shows the selected time. Its tip traces the seasonal curves. Aries and Libra share the equinox line. A dot marks the current zodiac sign. The two halves exchange places in the southern hemisphere. The inscription *Silens loquor* means “I speak in silence.”

- **Wall orientation** starts facing the equator, due south in the northern hemisphere and due north in the southern hemisphere. Turn it up to 45° east for more morning light or west for more afternoon light. The hour lines, equinox slope, seasonal curves and illumination all change together.
- **Hour labels** default to Arabic. Saved preferences are preserved. Roman and hidden labels are available. On the stationary dial 09, 12 and 15 normally mark 09:00, noon and 15:00 solar time. A steep wall angle can put an outer hour off the face, in which case the label moves one hour closer to noon.
- **Imaginary night shadow** is on by default. When the Sun is below the horizon, a crescent and dashed pointer continue the hour lines. The dial switches between the noon and midnight scales when the pointer would turn behind the pin. On the stationary dial solar midnight uses the noon line. Roman night labels use a 12-hour scale and Arabic labels follow the chosen time format. This is a visual extension of the sundial, independent of the actual Moon. In Solar mode daytime shade leaves the wall without a pointer.
- **Show local time** controls the separate civil clock below the inscription. Preview time, date and model choices are temporary.

This is a stylised vertical dial. For readability the hour-line factor is bounded below at 0.30, seasonal depth is limited to 0.65–0.96 and long shadows stop at the edge of the painted field. Solar visibility uses the actual coordinates and wall bearing.

## Location and privacy

The watch calculates solar time locally. Meridiana sends no coordinates to a server. With automatic location enabled, the phone requests coordinates at startup and every six hours, rounded to 0.01°. The last coordinates are retained, initially Domodossola. Disable automatic location to enter coordinates manually. The Domodossola, London and Sydney presets use their own time zones on the watch and in the preview. The IANA daylight-saving transitions bundled at build time cover 2024–2037. Automatic location and other coordinates follow device time.

## Development

Use the Pebble SDK (tested with 4.44), Node.js 20 or newer, npm, Python 3.9+ with IANA time zone data, and a C compiler. From a clean checkout, run

```sh
npm ci
python3 tools/release.py
```

This runs the companion, time zone and solar geometry tests, builds all seven platforms and verifies `release/meridiana.pbw`. It also creates `preview.html`. Use `npm test` for the tests alone, or `pebble build` for a debug build after running `python3 prepare.py`.

The build generates the watch headers and offline settings page from shared outlines, palettes and time zone data. Run `uv run --with fonttools python tools/glyphs.py` only when changing the font artwork. The watch uses PBLKit for vector rendering and caches static layers when memory permits. See [third-party notices](THIRD_PARTY_NOTICES.txt) and the font licenses in `resources/`.
