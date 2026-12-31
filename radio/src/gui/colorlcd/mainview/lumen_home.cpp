/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "lumen_home.h"

#include "edgetx.h"
#include "rtc.h"
#include "strhelpers.h"

#include <stdio.h>
#include <string.h>

// Text color states used by the dashboard labels
#define LUMEN_STATE_ACCENT LV_STATE_USER_1
#define LUMEN_STATE_DIM LV_STATE_USER_2

// Implemented in model_telemetry.cpp
std::string getSensorCustomValue(uint8_t sensor, int32_t value, LcdFlags flags);

// Telemetry sensor labels to look for, in order of preference:
// 0 = link quality, 1 = RSSI, 2 = receiver battery, 3 = used capacity
static const char* const sensorNames[4][4] = {
    {"RQly", "TQly", "LQ", nullptr},
    {"RSSI", "1RSS", "2RSS", "Sgnl"},
    {"RxBt", "VFAS", "Batt", "A1"},
    {"Capa", "mAh", "Fuel", nullptr},
};

static bool sameLabel(const char* a, const char* b)
{
  while (*a && *b) {
    char ca = *a;
    char cb = *b;
    if (ca >= 'A' && ca <= 'Z') ca = ca - 'A' + 'a';
    if (cb >= 'A' && cb <= 'Z') cb = cb - 'A' + 'a';
    if (ca != cb) return false;
    a++;
    b++;
  }
  return *a == 0 && *b == 0;
}

static int findSensor(int card)
{
  for (uint8_t i = 0; i < MAX_TELEMETRY_SENSORS; i++) {
    const TelemetrySensor& sensor = g_model.telemetrySensors[i];
    if (!sensor.isAvailable()) continue;
    for (int j = 0; j < 4; j++) {
      const char* name = sensorNames[card][j];
      if (!name) break;
      if (sameLabel(sensor.label, name)) return i;
    }
  }
  return -1;
}

static lv_obj_t* makeCard(lv_obj_t* parent, coord_t x, coord_t y, coord_t w,
                          coord_t h, LcdColorIndex bg)
{
  lv_obj_t* card = lv_obj_create(parent);
  lv_obj_set_pos(card, x, y);
  lv_obj_set_size(card, w, h);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_radius(card, 6, LV_PART_MAIN);
  lv_obj_set_style_pad_all(card, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(card, 0, LV_PART_MAIN);
  lv_obj_set_style_outline_width(card, 0, LV_PART_MAIN);
  etx_solid_bg(card, bg);
  return card;
}

static lv_obj_t* makeLabel(lv_obj_t* parent, FontIndex font,
                           LcdColorIndex color)
{
  lv_obj_t* lbl = etx_label_create(parent, font);
  etx_txt_color(lbl, color);
  lv_label_set_text(lbl, "");
  return lbl;
}

LumenHome::LumenHome(Window* parent) : Window(parent, {0, 0, LCD_W, LCD_H})
{
  setWindowFlag(NO_FOCUS | NO_CLICK);
  lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_pad_all(lvobj, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(lvobj, 0, LV_PART_MAIN);
  lv_obj_set_style_radius(lvobj, 0, LV_PART_MAIN);
  etx_solid_bg(lvobj, COLOR_THEME_SECONDARY3_INDEX);

  build();
  refresh();
}

void LumenHome::build()
{
  const coord_t W = LCD_W;
  const coord_t H = LCD_H;
  const coord_t m = H / 60;           // 4 px on 320x240
  const coord_t gap = m;
  const coord_t hdrH = H * 26 / 240;  // 26 px
  const coord_t ftrH = H * 30 / 240;  // 30 px
  const coord_t contentY = hdrH + m;
  const coord_t contentH = H - contentY - ftrH - m;
  const coord_t leftW = W * 45 / 100;
  const coord_t rightX = m + leftW + gap;
  const coord_t rightW = W - m - rightX;
  const coord_t cardW = (rightW - gap) / 2;
  const coord_t cardH = (contentH - gap) / 2;

  // ---- Header: accent bar, model name, TX battery, clock ----
  lv_obj_t* accent = makeCard(lvobj, m, hdrH / 2 - 7, 4, 14,
                              COLOR_THEME_FOCUS_INDEX);
  lv_obj_set_style_radius(accent, 2, LV_PART_MAIN);

  modelLabel = makeLabel(lvobj, FONT_BOLD_INDEX, COLOR_THEME_PRIMARY1_INDEX);
  lv_obj_set_pos(modelLabel, m + 8, hdrH / 2 - 9);
  lv_obj_set_size(modelLabel, W - (m + 8) - 124, 18);
  lv_label_set_long_mode(modelLabel, LV_LABEL_LONG_DOT);
  etx_obj_add_style(modelLabel, styles->text_align_left, LV_PART_MAIN);

  txVoltLabel = makeLabel(lvobj, FONT_XXS_INDEX, COLOR_THEME_PRIMARY3_INDEX);
  lv_obj_set_pos(txVoltLabel, W - m - 50 - 66, hdrH / 2 - 5);
  lv_obj_set_size(txVoltLabel, 60, 12);
  etx_obj_add_style(txVoltLabel, styles->text_align_right, LV_PART_MAIN);

  clockLabel = makeLabel(lvobj, FONT_BOLD_INDEX, COLOR_THEME_FOCUS_INDEX);
  lv_obj_set_pos(clockLabel, W - m - 50, hdrH / 2 - 9);
  lv_obj_set_size(clockLabel, 50, 18);
  etx_obj_add_style(clockLabel, styles->text_align_right, LV_PART_MAIN);

  // ---- Flight timer card ----
  lv_obj_t* timerCard = makeCard(lvobj, m, contentY, leftW, contentH,
                                 COLOR_THEME_SECONDARY2_INDEX);

  lv_obj_t* timerTitle =
      makeLabel(timerCard, FONT_XXS_INDEX, COLOR_THEME_PRIMARY3_INDEX);
  lv_obj_set_pos(timerTitle, 10, 8);
  lv_obj_set_size(timerTitle, leftW - 20, 12);
  lv_label_set_text(timerTitle, "FLIGHT TIMER");
  etx_obj_add_style(timerTitle, styles->text_align_left, LV_PART_MAIN);

  timerLimitLabel =
      makeLabel(timerCard, FONT_XXS_INDEX, COLOR_THEME_PRIMARY3_INDEX);
  lv_obj_set_pos(timerLimitLabel, leftW - 62, 8);
  lv_obj_set_size(timerLimitLabel, 52, 12);
  etx_obj_add_style(timerLimitLabel, styles->text_align_right, LV_PART_MAIN);

  timerValue = makeLabel(timerCard, FONT_XL_INDEX, COLOR_THEME_PRIMARY1_INDEX);
  etx_txt_color(timerValue, COLOR_THEME_WARNING_INDEX,
                LV_PART_MAIN | ETX_STATE_WARNING);
  lv_obj_set_pos(timerValue, 4, 36);
  lv_obj_set_size(timerValue, leftW - 8, 40);
  etx_obj_add_style(timerValue, styles->text_align_center, LV_PART_MAIN);

  // Progress bar
  coord_t barW = leftW - 24;
  timerBarTrack = makeCard(timerCard, 12, 92, barW, 6,
                           COLOR_THEME_EDIT_INDEX);
  lv_obj_set_style_radius(timerBarTrack, 3, LV_PART_MAIN);

  timerBarFill = makeCard(timerBarTrack, 0, 0, 0, 6,
                          COLOR_THEME_FOCUS_INDEX);
  lv_obj_set_style_radius(timerBarFill, 3, LV_PART_MAIN);
  lv_obj_add_flag(timerBarFill, LV_OBJ_FLAG_HIDDEN);

  // Timer 2
  timer2Label =
      makeLabel(timerCard, FONT_XXS_INDEX, COLOR_THEME_PRIMARY3_INDEX);
  lv_obj_set_pos(timer2Label, 10, contentH - 44);
  lv_obj_set_size(timer2Label, leftW - 20, 12);
  lv_label_set_text(timer2Label, "TIMER 2");
  etx_obj_add_style(timer2Label, styles->text_align_left, LV_PART_MAIN);

  timer2Value = makeLabel(timerCard, FONT_L_INDEX, COLOR_THEME_PRIMARY1_INDEX);
  etx_txt_color(timer2Value, COLOR_THEME_WARNING_INDEX,
                LV_PART_MAIN | ETX_STATE_WARNING);
  lv_obj_set_pos(timer2Value, 10, contentH - 31);
  lv_obj_set_size(timer2Value, leftW - 20, 26);
  etx_obj_add_style(timer2Value, styles->text_align_left, LV_PART_MAIN);

  // ---- Telemetry cards (2 x 2) ----
  static const char* const statTitles[STAT_COUNT] = {
      "LINK QUALITY", "RSSI", "BATTERY", "USED"};

  for (int i = 0; i < STAT_COUNT; i++) {
    coord_t cx = rightX + (i % 2) * (cardW + gap);
    coord_t cy = contentY + (i / 2) * (cardH + gap);

    lv_obj_t* card = makeCard(lvobj, cx, cy, cardW, cardH,
                              COLOR_THEME_SECONDARY2_INDEX);

    lv_obj_t* title =
        makeLabel(card, FONT_XXS_INDEX, COLOR_THEME_PRIMARY3_INDEX);
    lv_obj_set_pos(title, 8, 9);
    lv_obj_set_size(title, cardW - 16, 12);
    lv_label_set_text(title, statTitles[i]);
    etx_obj_add_style(title, styles->text_align_left, LV_PART_MAIN);

    lv_obj_t* val = makeLabel(card, FONT_L_INDEX, COLOR_THEME_PRIMARY1_INDEX);
    etx_txt_color(val, COLOR_THEME_FOCUS_INDEX,
                  LV_PART_MAIN | LUMEN_STATE_ACCENT);
    etx_txt_color(val, COLOR_THEME_DISABLED_INDEX,
                  LV_PART_MAIN | LUMEN_STATE_DIM);
    lv_obj_set_pos(val, 2, cardH - 40);
    lv_obj_set_size(val, cardW - 4, 26);
    lv_label_set_long_mode(val, LV_LABEL_LONG_DOT);
    etx_obj_add_style(val, styles->text_align_center, LV_PART_MAIN);
    lv_label_set_text(val, "--");
    lv_obj_add_state(val, LUMEN_STATE_DIM);
    statValue[i] = val;
  }

  // ---- Footer: flight mode chip, Lumen wordmark ----
  const coord_t chipH = 20;
  const coord_t chipY = (H - ftrH) + (ftrH - chipH) / 2;
  const coord_t chipW = 44;

  modeChip = makeCard(lvobj, m, chipY, chipW, chipH,
                      COLOR_THEME_SECONDARY2_INDEX);
  lv_obj_set_style_radius(modeChip, chipH / 2, LV_PART_MAIN);

  modeLabel = makeLabel(modeChip, FONT_XXS_INDEX, COLOR_THEME_PRIMARY3_INDEX);
  etx_txt_color(modeLabel, COLOR_THEME_FOCUS_INDEX,
                LV_PART_MAIN | LUMEN_STATE_ACCENT);
  lv_obj_set_pos(modeLabel, 0, (chipH - 12) / 2);
  lv_obj_set_size(modeLabel, chipW, 12);
  etx_obj_add_style(modeLabel, styles->text_align_center, LV_PART_MAIN);

  lv_obj_t* wordmark =
      makeLabel(lvobj, FONT_XXS_INDEX, COLOR_THEME_FOCUS_INDEX);
  lv_obj_set_pos(wordmark, W - m - 100, chipY + (chipH - 12) / 2);
  lv_obj_set_size(wordmark, 100, 12);
  lv_label_set_text(wordmark, "LUMEN OS");
  etx_obj_add_style(wordmark, styles->text_align_right, LV_PART_MAIN);
}

void LumenHome::setText(lv_obj_t* label, const char* text)
{
  const char* cur = lv_label_get_text(label);
  if (cur && strcmp(cur, text) == 0) return;
  lv_label_set_text(label, text);
}

void LumenHome::updateSensor(int card, const char* text, bool available,
                             bool accent)
{
  lv_obj_t* val = statValue[card];
  setText(val, text);
  if (!available) {
    lv_obj_clear_state(val, LUMEN_STATE_ACCENT);
    lv_obj_add_state(val, LUMEN_STATE_DIM);
  } else {
    lv_obj_clear_state(val, LUMEN_STATE_DIM);
    if (accent)
      lv_obj_add_state(val, LUMEN_STATE_ACCENT);
    else
      lv_obj_clear_state(val, LUMEN_STATE_ACCENT);
  }
}

void LumenHome::refresh()
{
  if (deleted()) return;

  const coord_t leftW = LCD_W * 45 / 100;
  const coord_t barW = leftW - 24;

  char buf[32];

  // Model name
  char nameBuf[LEN_MODEL_NAME + 1];
  strAppend(nameBuf, g_model.header.name, LEN_MODEL_NAME);
  if (!nameBuf[0]) strcpy(nameBuf, "Model");
  setText(modelLabel, nameBuf);

  // Clock (24h)
  struct gtm t;
  gettime(&t);
  snprintf(buf, sizeof(buf), "%02d:%02d", (int)t.tm_hour, (int)t.tm_min);
  setText(clockLabel, buf);

  // Transmitter battery voltage
  getvalue_t vbat = getValue(MIXSRC_TX_VOLTAGE);
  if (vbat > 0) {
    const char* num =
        getSourceCustomValueString(MIXSRC_TX_VOLTAGE, (int32_t)vbat, 0);
    snprintf(buf, sizeof(buf), "TX %sV", num);
  } else {
    strcpy(buf, "TX --");
  }
  setText(txVoltLabel, buf);

  // Timer 1 (main flight timer)
  const TimerData& td = g_model.timers[0];
  const TimerState& ts = timersStates[0];
  int val = ts.val;
  int av = val < 0 ? -val : val;

  TimerOptions opt;
  opt.options = (av >= 3600) ? SHOW_TIME : SHOW_TIMER;
  char tbuf[LEN_TIMER_STRING];
  getTimerString(tbuf, av, opt);
  setText(timerValue, tbuf);

  if (val < 0)
    lv_obj_add_state(timerValue, ETX_STATE_WARNING);
  else
    lv_obj_clear_state(timerValue, ETX_STATE_WARNING);

  // Configured timer start, shown as "/5:00"
  int start = (int)td.start;
  if (start > 0) {
    TimerOptions sopt;
    sopt.options = (start >= 3600) ? SHOW_TIME : SHOW_TIMER;
    char sbuf[LEN_TIMER_STRING];
    getTimerString(sbuf, start, sopt);
    snprintf(buf, sizeof(buf), "/%s", sbuf);
  } else {
    buf[0] = 0;
  }
  setText(timerLimitLabel, buf);

  // Progress bar: part of the configured countdown timer already used
  int pct = 0;
  if (start > 0) {
    int used = start - val;
    if (used < 0) used = 0;
    pct = (used * 100) / start;
    if (pct > 100) pct = 100;
  }
  if (pct != lastPct) {
    lastPct = pct;
    if (pct <= 0) {
      lv_obj_add_flag(timerBarFill, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_clear_flag(timerBarFill, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_width(timerBarFill, barW * pct / 100);
    }
  }

  // Timer 2
  int v2 = timersStates[1].val;
  int a2 = v2 < 0 ? -v2 : v2;
  TimerOptions o2;
  o2.options = (a2 >= 3600) ? SHOW_TIME : SHOW_TIMER;
  char t2[LEN_TIMER_STRING];
  getTimerString(t2, a2, o2);
  setText(timer2Value, t2);
  if (v2 < 0)
    lv_obj_add_state(timer2Value, ETX_STATE_WARNING);
  else
    lv_obj_clear_state(timer2Value, ETX_STATE_WARNING);

  // Telemetry cards: look up sensors again once per second
  uint32_t now = get_tmr10ms();
  bool scan = (lastSensorScan == 0) ||
              ((uint32_t)(now - lastSensorScan) >= 100);
  if (scan) lastSensorScan = now;

  for (int i = 0; i < STAT_COUNT; i++) {
    if (scan) sensorIdx[i] = findSensor(i);

    char sbuf[24];
    bool avail = false;
    int idx = sensorIdx[i];
    if (idx >= 0) {
      TelemetryItem& item = telemetryItems[idx];
      if (item.isAvailable() && !item.isOld()) {
        int32_t v =
            (int32_t)getValue((mixsrc_t)(MIXSRC_FIRST_TELEM + idx * 3));
        std::string s = getSensorCustomValue((uint8_t)idx, v, 0);
        if (!s.empty()) {
          strncpy(sbuf, s.c_str(), sizeof(sbuf) - 1);
          sbuf[sizeof(sbuf) - 1] = 0;
          avail = true;
        }
      }
    }
    if (!avail) strcpy(sbuf, "--");
    updateSensor(i, sbuf, avail, i == 0);
  }

  // Flight mode chip
  uint8_t fm = getFlightMode();
  bool active = fm > 0;
  if (fm == 0) {
    strcpy(buf, "---");
  } else {
    char mbuf[LEN_FLIGHT_MODE_NAME + 1];
    strAppend(mbuf, g_model.flightModeData[fm].name, LEN_FLIGHT_MODE_NAME);
    if (!mbuf[0]) snprintf(mbuf, sizeof(mbuf), "FM%u", (unsigned)fm);
    strcpy(buf, mbuf);
  }
  setText(modeLabel, buf);
  if (active != lastModeActive) {
    lastModeActive = active;
    if (active)
      lv_obj_add_state(modeLabel, LUMEN_STATE_ACCENT);
    else
      lv_obj_clear_state(modeLabel, LUMEN_STATE_ACCENT);
  }
  coord_t tw = getTextWidth(buf, 0, FONT(XXS)) + 18;
  if (tw < 44) tw = 44;
  if (lv_obj_get_width(modeChip) != tw) {
    lv_obj_set_width(modeChip, tw);
    lv_obj_set_width(modeLabel, tw);
  }
}
