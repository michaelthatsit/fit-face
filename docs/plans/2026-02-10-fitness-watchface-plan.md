# Fitness Watchface Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Build a workout-focused Pebble watchface for Emery that displays time, HR zone, and 4 configurable corner metrics with zone-based background colors.

**Architecture:** Single-window watchface with 6 text layers (time, zone label, 4 corners). A 1-second AppTimer polls health data and updates the display. Clay provides configuration (age, vibration toggle, corner assignments). Settings persisted via `persist_write_data`.

**Tech Stack:** Pebble SDK 3, C, Clay (@rebble/clay), PebbleKit JS

---

### Task 1: Project Configuration

**Files:**
- Modify: `package.json`

**Step 1: Update package.json**

Set watchface mode, target emery only, add capabilities, add message keys, add Clay dependency:

```json
{
  "name": "fit-face",
  "author": "MakeAwesomeHappen",
  "version": "1.0.0",
  "keywords": ["pebble-app"],
  "private": true,
  "dependencies": {
    "@rebble/clay": "^1.0.0"
  },
  "pebble": {
    "displayName": "Fit Face",
    "uuid": "24fbec4f-d5c1-4aeb-96c6-0a7ed8a5c432",
    "sdkVersion": "3",
    "enableMultiJS": true,
    "targetPlatforms": [
      "emery"
    ],
    "watchapp": {
      "watchface": true
    },
    "capabilities": [
      "health",
      "configurable"
    ],
    "messageKeys": [
      "Age",
      "VibrateOnZoneChange",
      "CornerTopLeft",
      "CornerTopRight",
      "CornerBottomLeft",
      "CornerBottomRight"
    ],
    "resources": {
      "media": []
    }
  }
}
```

**Step 2: Install Clay**

Run: `pebble package install @rebble/clay`

**Step 3: Build to verify config**

Run: `pebble build`
Expected: Build succeeds (the C code won't compile yet since we'll rewrite it, but package config should be valid)

**Step 4: Commit**

```bash
git add package.json
git commit -m "Configure project: emery-only watchface with health, Clay deps"
```

---

### Task 2: Clay Configuration (JS Side)

**Files:**
- Create: `src/pkjs/config.js`
- Create: `src/pkjs/index.js`

**Step 1: Create Clay config definition**

Create `src/pkjs/config.js`:

```javascript
module.exports = [
  {
    "type": "heading",
    "defaultValue": "Fit Face Settings"
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Profile"
      },
      {
        "type": "input",
        "messageKey": "Age",
        "label": "Age",
        "defaultValue": "30",
        "attributes": {
          "placeholder": "Enter your age",
          "type": "number"
        }
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Alerts"
      },
      {
        "type": "toggle",
        "messageKey": "VibrateOnZoneChange",
        "label": "Vibrate on Zone Change",
        "defaultValue": true
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Corner Layout"
      },
      {
        "type": "select",
        "messageKey": "CornerTopLeft",
        "label": "Top Left",
        "defaultValue": "0",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      },
      {
        "type": "select",
        "messageKey": "CornerTopRight",
        "label": "Top Right",
        "defaultValue": "1",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      },
      {
        "type": "select",
        "messageKey": "CornerBottomLeft",
        "label": "Bottom Left",
        "defaultValue": "2",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      },
      {
        "type": "select",
        "messageKey": "CornerBottomRight",
        "label": "Bottom Right",
        "defaultValue": "3",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save Settings"
  }
];
```

**Step 2: Create Clay initialization**

Create `src/pkjs/index.js`:

```javascript
var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var clay = new Clay(clayConfig);
```

**Step 3: Commit**

```bash
git add src/pkjs/config.js src/pkjs/index.js
git commit -m "Add Clay config: age, vibration toggle, corner layout"
```

---

### Task 3: Core Watchface — Settings, Window, and Time Display

**Files:**
- Rewrite: `src/c/fit-face.c`

**Step 1: Write the settings struct, persistence, and basic window with time display**

This step creates the foundation: settings management, window with time layer and zone label, and a tick handler that updates time every minute.

```c
#include <pebble.h>

// --- Settings ---

#define SETTINGS_KEY 1

typedef struct {
  int age;
  bool vibrate_on_zone_change;
  int corner_top_left;     // 0=HR, 1=Zone Time, 2=Steps, 3=Distance
  int corner_top_right;
  int corner_bottom_left;
  int corner_bottom_right;
} Settings;

static Settings s_settings;

static void prv_default_settings(void) {
  s_settings.age = 30;
  s_settings.vibrate_on_zone_change = true;
  s_settings.corner_top_left = 0;
  s_settings.corner_top_right = 1;
  s_settings.corner_bottom_left = 2;
  s_settings.corner_bottom_right = 3;
}

static void prv_load_settings(void) {
  prv_default_settings();
  persist_read_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
}

static void prv_save_settings(void) {
  persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
}

// --- UI Elements ---

static Window *s_window;
static TextLayer *s_time_layer;
static TextLayer *s_zone_layer;
static TextLayer *s_corner_layers[4]; // TL, TR, BL, BR

static char s_time_buf[6];   // "HH:MM"
static char s_zone_buf[8];   // "Zone X" or ""
static char s_corner_bufs[4][16];

// --- Zone Colors ---

static GColor prv_zone_color(int zone) {
  switch (zone) {
    case 1: return GColorVividCerulean;
    case 2: return GColorKellyGreen;
    case 3: return GColorPurple;
    case 4: return GColorChromeYellow;
    case 5: return GColorRed;
    default: return GColorWhite;
  }
}

// --- Health State ---

static int s_current_zone;
static int s_current_hr;
static int s_zone_seconds[5]; // cumulative seconds per zone (index 0 = zone 1)
static int s_baseline_steps;
static int s_baseline_distance;
static bool s_baseline_set;

// --- Zone Calculation ---

static int prv_max_hr(void) {
  return (int)(208 - (0.7 * s_settings.age));
}

static int prv_hr_zone(int hr) {
  int max = prv_max_hr();
  if (max <= 0) return 0;
  int pct = (hr * 100) / max;
  if (pct >= 90) return 5;
  if (pct >= 80) return 4;
  if (pct >= 70) return 3;
  if (pct >= 60) return 2;
  if (pct >= 50) return 1;
  return 0;
}

// --- Forward declarations ---

static void prv_update_display(void);

// --- Time ---

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  strftime(s_time_buf, sizeof(s_time_buf), clock_is_24h_style() ? "%H:%M" : "%I:%M", tick_time);
  // Remove leading zero for 12h
  if (!clock_is_24h_style() && s_time_buf[0] == '0') {
    memmove(s_time_buf, s_time_buf + 1, strlen(s_time_buf));
  }
  text_layer_set_text(s_time_layer, s_time_buf);
}

// --- Health Polling ---

static AppTimer *s_health_timer;

static void prv_format_corner(int corner_type, char *buf, size_t buf_size) {
  switch (corner_type) {
    case 0: // Heart Rate
      snprintf(buf, buf_size, "%d", s_current_hr);
      break;
    case 1: { // Zone Time
      int secs = 0;
      if (s_current_zone >= 1 && s_current_zone <= 5) {
        secs = s_zone_seconds[s_current_zone - 1];
      }
      snprintf(buf, buf_size, "%d:%02d", secs / 60, secs % 60);
      break;
    }
    case 2: { // Steps
      int steps = (int)health_service_sum_today(HealthMetricStepCount) - s_baseline_steps;
      if (steps < 0) steps = 0;
      snprintf(buf, buf_size, "%d", steps);
      break;
    }
    case 3: { // Distance
      int meters = (int)health_service_sum_today(HealthMetricWalkedDistanceMeters) - s_baseline_distance;
      if (meters < 0) meters = 0;
      if (meters >= 1000) {
        snprintf(buf, buf_size, "%d.%d mi", (meters * 10 / 1609) / 10, (meters * 10 / 1609) % 10);
      } else {
        snprintf(buf, buf_size, "%d.%02d mi", 0, meters * 100 / 1609);
      }
      break;
    }
  }
}

static void prv_health_timer_callback(void *data) {
  // Set baseline on first poll
  if (!s_baseline_set) {
    s_baseline_steps = (int)health_service_sum_today(HealthMetricStepCount);
    s_baseline_distance = (int)health_service_sum_today(HealthMetricWalkedDistanceMeters);
    s_baseline_set = true;
  }

  // Read heart rate
  s_current_hr = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);

  // Calculate zone
  int new_zone = prv_hr_zone(s_current_hr);

  // Zone change vibration
  if (new_zone != s_current_zone && s_current_zone != 0 && s_settings.vibrate_on_zone_change) {
    vibes_short_pulse();
  }
  s_current_zone = new_zone;

  // Increment zone time
  if (s_current_zone >= 1 && s_current_zone <= 5) {
    s_zone_seconds[s_current_zone - 1]++;
  }

  prv_update_display();

  // Schedule next tick
  s_health_timer = app_timer_register(1000, prv_health_timer_callback, NULL);
}

// --- Display Update ---

static void prv_update_display(void) {
  // Background color
  window_set_background_color(s_window, prv_zone_color(s_current_zone));

  // Zone label
  if (s_current_zone >= 1 && s_current_zone <= 5) {
    snprintf(s_zone_buf, sizeof(s_zone_buf), "Zone %d", s_current_zone);
  } else {
    snprintf(s_zone_buf, sizeof(s_zone_buf), " ");
  }
  text_layer_set_text(s_zone_layer, s_zone_buf);

  // Corner data
  int corner_types[4] = {
    s_settings.corner_top_left,
    s_settings.corner_top_right,
    s_settings.corner_bottom_left,
    s_settings.corner_bottom_right
  };
  for (int i = 0; i < 4; i++) {
    prv_format_corner(corner_types[i], s_corner_bufs[i], sizeof(s_corner_bufs[i]));
    text_layer_set_text(s_corner_layers[i], s_corner_bufs[i]);
  }
}

// --- AppMessage (Clay) ---

static void prv_inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple *age_t = dict_find(iter, MESSAGE_KEY_Age);
  if (age_t) {
    s_settings.age = atoi(age_t->value->cstring);
  }

  Tuple *vib_t = dict_find(iter, MESSAGE_KEY_VibrateOnZoneChange);
  if (vib_t) {
    s_settings.vibrate_on_zone_change = vib_t->value->int32 == 1;
  }

  Tuple *ctl_t = dict_find(iter, MESSAGE_KEY_CornerTopLeft);
  if (ctl_t) s_settings.corner_top_left = atoi(ctl_t->value->cstring);

  Tuple *ctr_t = dict_find(iter, MESSAGE_KEY_CornerTopRight);
  if (ctr_t) s_settings.corner_top_right = atoi(ctr_t->value->cstring);

  Tuple *cbl_t = dict_find(iter, MESSAGE_KEY_CornerBottomLeft);
  if (cbl_t) s_settings.corner_bottom_left = atoi(cbl_t->value->cstring);

  Tuple *cbr_t = dict_find(iter, MESSAGE_KEY_CornerBottomRight);
  if (cbr_t) s_settings.corner_bottom_right = atoi(cbr_t->value->cstring);

  prv_save_settings();
  prv_update_display();
}

// --- Window ---

#define CORNER_MARGIN_X 8
#define CORNER_MARGIN_Y 6

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  GFont font_time = fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS);
  GFont font_corner = fonts_get_system_font(FONT_KEY_LECO_20_BOLD_NUMBERS);
  GFont font_zone = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);

  // Time layer — centered
  s_time_layer = text_layer_create(GRect(0, bounds.size.h / 2 - 32, bounds.size.w, 50));
  text_layer_set_font(s_time_layer, font_time);
  text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);
  text_layer_set_background_color(s_time_layer, GColorClear);
  text_layer_set_text_color(s_time_layer, GColorBlack);
  layer_add_child(root, text_layer_get_layer(s_time_layer));

  // Zone label — below time
  s_zone_layer = text_layer_create(GRect(0, bounds.size.h / 2 + 16, bounds.size.w, 28));
  text_layer_set_font(s_zone_layer, font_zone);
  text_layer_set_text_alignment(s_zone_layer, GTextAlignmentCenter);
  text_layer_set_background_color(s_zone_layer, GColorClear);
  text_layer_set_text_color(s_zone_layer, GColorBlack);
  layer_add_child(root, text_layer_get_layer(s_zone_layer));

  // Corner layers: TL, TR, BL, BR
  GTextAlignment aligns[4] = {
    GTextAlignmentLeft, GTextAlignmentRight,
    GTextAlignmentLeft, GTextAlignmentRight
  };
  int y_positions[4] = {
    CORNER_MARGIN_Y, CORNER_MARGIN_Y,
    bounds.size.h - 28 - CORNER_MARGIN_Y, bounds.size.h - 28 - CORNER_MARGIN_Y
  };

  for (int i = 0; i < 4; i++) {
    s_corner_layers[i] = text_layer_create(
      GRect(CORNER_MARGIN_X, y_positions[i], bounds.size.w - 2 * CORNER_MARGIN_X, 28)
    );
    text_layer_set_font(s_corner_layers[i], font_corner);
    text_layer_set_text_alignment(s_corner_layers[i], aligns[i]);
    text_layer_set_background_color(s_corner_layers[i], GColorClear);
    text_layer_set_text_color(s_corner_layers[i], GColorBlack);
    layer_add_child(root, text_layer_get_layer(s_corner_layers[i]));
  }

  // Initial time
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  prv_tick_handler(t, MINUTE_UNIT);

  // Initial display
  prv_update_display();
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_time_layer);
  text_layer_destroy(s_zone_layer);
  for (int i = 0; i < 4; i++) {
    text_layer_destroy(s_corner_layers[i]);
  }
}

// --- Init / Deinit ---

static void prv_init(void) {
  prv_load_settings();

  s_window = window_create();
  window_set_background_color(s_window, GColorWhite);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);

  // Subscribe to time updates
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick_handler);

  // Subscribe to health events
  health_service_events_subscribe(NULL, NULL);

  // Start health polling timer
  s_health_timer = app_timer_register(1000, prv_health_timer_callback, NULL);

  // AppMessage
  app_message_register_inbox_received(prv_inbox_received_handler);
  app_message_open(256, 64);
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  health_service_events_unsubscribe();
  if (s_health_timer) {
    app_timer_cancel(s_health_timer);
  }
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
```

**Step 2: Build and verify**

Run: `pebble build`
Expected: Build succeeds for emery platform

**Step 3: Install on emulator and screenshot**

Run: `pebble install --emulator basalt` (Note: emery emulator may need to be used)
Run: `pebble screenshot --emulator basalt --scale 6 --no-open screenshot.png`

Verify: Time displays centered, corner data shows, background is white (no HR data in emulator).

**Step 4: Commit**

```bash
git add src/c/fit-face.c
git commit -m "Implement core watchface: time, zones, health polling, corners"
```

---

### Task 4: Build, Install, and Verify

**Step 1: Build the full project**

Run: `pebble build`
Expected: Successful build for emery

**Step 2: Install on emulator**

Run: `pebble install --emulator emery`

**Step 3: Take screenshot and verify layout**

Run: `pebble screenshot --emulator emery --scale 6 --no-open screenshot.png`

Verify:
- Time centered in LECO 42
- Zone label below time
- 4 corner data values in correct positions
- White background (no HR in emulator)
- All text black

**Step 4: Iterate on layout if needed**

If spacing/positions look off, adjust the GRect values in `prv_window_load` and re-build/screenshot.

**Step 5: Final commit**

```bash
git add -A
git commit -m "Verify watchface layout on emery emulator"
```

---

## Notes

- The emulator won't have real heart rate data, so the background will stay white and HR will show 0. Zone time won't accumulate. Steps/distance delta will be 0. This is expected.
- Distance is displayed in miles with one decimal place (conversion: meters / 1609).
- The `health_service_events_subscribe(NULL, NULL)` call is needed to enable health service access even though we poll via timer rather than using the event handler.
- Clay select values come as strings, so we use `atoi()` to convert them.
- The first health poll also vibrates are suppressed by checking `s_current_zone != 0` (no vibration on initial zone detection from 0).
