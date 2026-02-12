#include <pebble.h>

// --- Demo Mode ---
// Build with -DDEMO_ZONE=N (0-5) to show dummy data for screenshots
// e.g. pebble build -- -DDEMO_ZONE=3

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
static GFont s_font_zone_text;        // Chakra Petch for "ZONE"

static char s_time_buf[6];   // "HH:MM"
static char s_zone_buf[8]; // "ZONE 0"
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

// --- Health Event Handler ---

static void prv_health_handler(HealthEventType event, void *context) {
  // No-op: we poll via AppTimer instead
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
    case 3: { // Distance (miles)
      int meters = (int)health_service_sum_today(HealthMetricWalkedDistanceMeters) - s_baseline_distance;
      if (meters < 0) meters = 0;
      if (meters >= 1000) {
        snprintf(buf, buf_size, "%d.%d", (meters * 10 / 1609) / 10, (meters * 10 / 1609) % 10);
      } else {
        snprintf(buf, buf_size, "0.%02d", meters * 100 / 1609);
      }
      break;
    }
  }
}

static void prv_health_timer_callback(void *data) {
#ifdef DEMO_ZONE
  // Demo mode: inject fake data for screenshots
  s_current_zone = DEMO_ZONE;
  // Fake HR values per zone (age 30, max HR ~187)
  static const int demo_hr[] = {62, 98, 118, 137, 156, 174};
  s_current_hr = demo_hr[DEMO_ZONE];
  // Fake zone times (seconds spent in current zone)
  if (DEMO_ZONE >= 1 && DEMO_ZONE <= 5) {
    static const int demo_zt[] = {0, 97, 143, 82, 64, 38}; // 1:37, 2:23, 1:22, 1:04, 0:38
    s_zone_seconds[DEMO_ZONE - 1] = demo_zt[DEMO_ZONE];
  }
  // Fake steps/distance — override baseline so corners show these values
  s_baseline_set = true;
  s_baseline_steps = (int)health_service_sum_today(HealthMetricStepCount) - (1247 + DEMO_ZONE * 800);
  s_baseline_distance = (int)health_service_sum_today(HealthMetricWalkedDistanceMeters) - (402 + DEMO_ZONE * 500);
#else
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

  // Zone change vibration — vibrate N times for zone N
  if (new_zone != s_current_zone && new_zone >= 1 && s_settings.vibrate_on_zone_change) {
    // Pattern: [vib, pause, vib, pause, ...] — N vibrations
    uint32_t segments[10]; // max 5 vibes * 2 segments each
    int count = new_zone * 2 - 1; // N vibes + (N-1) pauses
    for (int i = 0; i < count; i++) {
      segments[i] = (i % 2 == 0) ? 200 : 150; // 200ms vibe, 150ms pause
    }
    VibePattern pattern = { .durations = segments, .num_segments = count };
    vibes_enqueue_custom_pattern(pattern);
  }
  s_current_zone = new_zone;

  // Increment zone time
  if (s_current_zone >= 1 && s_current_zone <= 5) {
    s_zone_seconds[s_current_zone - 1]++;
  }
#endif

  prv_update_display();

  // Schedule next tick
  s_health_timer = app_timer_register(1000, prv_health_timer_callback, NULL);
}

// --- Display Update ---

static void prv_update_display(void) {
  // Background color (skip on B&W displays)
#if defined(PBL_COLOR)
  window_set_background_color(s_window, prv_zone_color(s_current_zone));
#endif

  // Zone label
  snprintf(s_zone_buf, sizeof(s_zone_buf), "ZONE %d", s_current_zone);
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

  s_font_zone_text = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_CHAKRA_PETCH_BOLD_26));

  // Time layer — centered, LECO 42
  s_time_layer = text_layer_create(GRect(0, bounds.size.h / 2 - 32, bounds.size.w, 50));
  text_layer_set_font(s_time_layer, fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS));
  text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);
  text_layer_set_background_color(s_time_layer, GColorClear);
  text_layer_set_text_color(s_time_layer, GColorBlack);
  layer_add_child(root, text_layer_get_layer(s_time_layer));

  // Zone label — centered, Chakra Petch
  s_zone_layer = text_layer_create(GRect(0, bounds.size.h / 2 + 18, bounds.size.w, 32));
  text_layer_set_font(s_zone_layer, s_font_zone_text);
  text_layer_set_text_alignment(s_zone_layer, GTextAlignmentCenter);
  text_layer_set_background_color(s_zone_layer, GColorClear);
  text_layer_set_text_color(s_zone_layer, GColorBlack);
  layer_add_child(root, text_layer_get_layer(s_zone_layer));

  // Corner layers: TL, TR, BL, BR — LECO 26
  GTextAlignment aligns[4] = {
    GTextAlignmentLeft, GTextAlignmentRight,
    GTextAlignmentLeft, GTextAlignmentRight
  };
  GFont corner_font;
  int corner_h;
#if defined(PBL_PLATFORM_DIORITE)
  corner_font = fonts_get_system_font(FONT_KEY_LECO_20_BOLD_NUMBERS);
  corner_h = 22;
#else
  corner_font = fonts_get_system_font(FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM);
  corner_h = 28;
#endif

  int y_positions[4] = {
    CORNER_MARGIN_Y, CORNER_MARGIN_Y,
    bounds.size.h - corner_h - CORNER_MARGIN_Y, bounds.size.h - corner_h - CORNER_MARGIN_Y
  };

  for (int i = 0; i < 4; i++) {
    s_corner_layers[i] = text_layer_create(
      GRect(CORNER_MARGIN_X, y_positions[i], bounds.size.w - 2 * CORNER_MARGIN_X, corner_h)
    );
    text_layer_set_font(s_corner_layers[i], corner_font);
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
  fonts_unload_custom_font(s_font_zone_text);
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
  health_service_events_subscribe(prv_health_handler, NULL);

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
