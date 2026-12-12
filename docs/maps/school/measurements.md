# Driving school: the standard car, measured

Measured on 3 Dec 2026 (master 0fef329a, the softer tyre grip) in the grey hall
`q3r_schoolmeasure` (`tools/maptools/make_school_measure.py`), default car,
keyboard input, `pmove_fixed 1`, `pmove_msec 8`. 1 m = 35.66 units (`CP_M_2_QU`).
Distances are from a standing start unless noted.

## Acceleration

| km/h | no NOS | | with NOS (held from the start) | |
|---|---|---|---|---|
| 60 | 1.6 s | 17 m (600 u) | 1.1 s | 9 m (305 u) |
| 80 | 2.5 s | 35 m (1,260 u) | 1.6 s | 20 m (720 u) |
| 100 | 4.0 s | 71 m (2,550 u) | 2.1 s | 35 m (1,230 u) |
| 130 | 6.8 s | 162 m (5,790 u) | 3.1 s | 67 m (2,390 u) |
| 150 | 10.0 s | 290 m (10,350 u) | 4.0 s | 104 m (3,720 u) |
| 180 | 18.4 s | 679 m (24,200 u) | 5.8 s | 187 m (6,660 u) |
| 200 | – | – | 7.5 s | 274 m (9,760 u) |
| top | 186 km/h | | 240 km/h | |

## Braking (full brake, straight)

| from | distance to a stop | time |
|---|---|---|
| 186 km/h | 104 m (3,690 u) | 4.3 s |
| 150 km/h | 64 m (2,280 u) | 3.6 s |
| 130 km/h | 45 m (1,620 u) | 3.1 s |
| 100 km/h | 26 m (930 u) | 2.5 s |
| 80 km/h | 19 m (660 u) | 2.1 s |
| 60 km/h | 9 m (330 u) | 1.6 s |

About 15 m/s² (1.5 g). Holding the brake on after the stop reverses the car.

## Turning

- Full lock and full throttle: the car circles at about 34 km/h on a radius of
  5 m (180 u), about 18 m/s² sideways.
- Full lock at 85 km/h (no handbrake): the car turns on about 22 m (780 u),
  slides and loses about 10 km/h a second; it weaves when the lock stays on.
- Handbrake with full lock at 83 km/h, held 1.6 s: the car turns 180° in
  about 1.2 s, travelling 25 m (900 u) on and 9 m (330 u) to the side, and
  stands at about 10 km/h.
- Coasting with full lock from 45 km/h: radius 3–5 m (100–170 u) once below 30 km/h.

## What it means for the lessons (sizes to start from)

Rule of thumb: a lesson's track at a mean of 100 km/h is about 1,000 units a
second, so a minute of driving is 50,000–60,000 units of road.

| Lesson | Size from the figures |
|---|---|
| 1 Driving | Slalom at 60–80 km/h: gates 25–35 m apart (900–1,250 u), 4–6 m side offset (150–210 u), gates 5 m wide narrowing to 3.5 m. |
| 2 Braking | 100 km/h needs 2,550 u of run-up, 130 km/h 5,800 u; the box 930 u / 1,620 u later; corners after braking from 130 to 60 km/h need about 35 m (1,250 u): boards at 100 / 50 / 25 m fit better than 150 / 100 / 50 m. |
| 3 Corners | Grip about 15 m/s² at speed: 60 km/h on R 18 m (650 u), 90 km/h on R 42 m (1,500 u), 120 km/h on R 74 m (2,640 u). |
| 4 Handbrake | A handbrake U-turn at 80 km/h needs 12 m (430 u) wide and 25 m (900 u) of run-out; hairpins R 6–8 m (210–290 u) at 30–40 km/h. |
| 5 NOS | A trap at 200 m (7,100 u): about 135 km/h without NOS, about 185 km/h with it. |
| 6–8 | From the above; jumps and surfaces measured when the lesson is built. |
