# Fitness Watchface Design

## Overview

Workout-focused Pebble watchface for Emery (200x228). Displays time, HR zone, and 4 configurable data corners. Background color changes based on current heart rate zone.

## Layout

```
┌──────────────────────────┐
│  142             12:34   │  <- corner data (~24px LECO)
│                          │
│                          │
│          10:35           │  <- time (~48px LECO)
│          Zone 3          │  <- zone label (~24px LECO)
│                          │
│                          │
│  1234            0.8 mi  │  <- corner data (~24px LECO)
└──────────────────────────┘
```

- All text: GColorBlack
- Zone-colored background when in a zone (1-5)
- GColorWhite background when below Zone 1 (< 50% max HR)

## Corner Data (configurable via Clay)

Defaults:
- Top-left: Current heart rate (BPM number only)
- Top-right: Cumulative time in current zone (MM:SS)
- Bottom-left: Step count since face launched (no commas)
- Bottom-right: Distance since face launched

## HR Zones

Max HR = 208 - (0.7 x age). Age entered in Clay config.

| Zone | % of Max HR | Background Color    |
|------|-------------|---------------------|
| --   | < 50%       | GColorWhite         |
| 1    | 50-60%      | GColorVividCerulean |
| 2    | 60-70%      | GColorKellyGreen    |
| 3    | 70-80%      | GColorPurple        |
| 4    | 80-90%      | GColorChromeYellow  |
| 5    | 90%+        | GColorRed           |

## Health Data

- Polled every 1 second via HealthEventHandler
- Steps and distance captured as baseline on launch, displayed as delta
- Cumulative zone time: 5 counters (one per zone), incremented each second

## Zone Change

- Optional vibration on zone change (configurable in Clay, default: on)
- "Zone X" label under time updates immediately

## Clay Configuration

Settings:
- Age (number input, required)
- Vibrate on zone change (toggle, default on)
- 4x corner assignment dropdowns (each: HR, Zone Time, Steps, Distance)

AppMessage keys:
- AGE — int
- VIBRATE_ON_ZONE_CHANGE — bool
- CORNER_TOP_LEFT — int (0=HR, 1=Zone Time, 2=Steps, 3=Distance)
- CORNER_TOP_RIGHT — int
- CORNER_BOTTOM_LEFT — int
- CORNER_BOTTOM_RIGHT — int

Settings persisted via persist_* API on watch.

## Font

LECO 1976 throughout:
- Time: ~48px
- Corner data & zone label: ~24px
