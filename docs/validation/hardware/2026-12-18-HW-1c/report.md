# HW-1c, December 18, 2026

The local evidence directory and archived APK identify the run as
`com.ramentime.hwtest` 0.1.125, built from Ramen Time source commit `84db9042`.
The preceding [HW-1b report](../2026-12-17-HW-1b/report.md) identifies the
physical device as a Pixel 10 Pro XL running Android 17.

## Eight-player soak

The recorded interval ran from 08:17:14 through 08:27:18. The
[performance CSV](soak-perf.csv) contains all 61 eight-player RamenPerf rows
timestamped within that interval, with 600 callbacks per row.

| Measurement | Result |
| --- | --- |
| Callback cadence | 59.00–60.01 Hz |
| Windows below 59.5 Hz | 11 of 61 |
| Windows with garbage collection | 39 of 61 (64%) |
| Android thermal status | 0 at all 10 samples |
| Battery temperature | 31.2–31.9 °C |

[Raw thermal samples](soak-thermal.txt) report battery temperature in tenths of
a degree Celsius. The callback data establishes callback cadence. Presented
FPS and GPU busy time were unverified. The fight GC rate exceeded the 25%
threshold used in HW-1b. The 10-minute run and its workload differ from the
earlier 15-minute exploration and probe soaks.

## Gameplay evidence

- [Eight virtual players in the lobby](P8-lobby-joined.png).
- D21 opening/Continue movement retest [before walking](D21-before-walk.png)
  and [after walking](D21-after-walk.png).
- Boss Suite pad disconnect and reconnect captures
  [after disconnect](BS1-2-out.png) and [after reconnect](BS1-3-replug.png).
  One automation invocation failed when the pad-list parser raised
  `ValueError: too many values to unpack (expected 2)`.
- [Soak end capture](soak-end.png).

The captures document the states reached during the retests. Full pass
criteria for D17, D21 and controller reconnect were not established in this
evidence review. HDMI, physical DualSense and airplane-mode coverage remain
unverified here. This report was reconstructed from the saved artifacts.
