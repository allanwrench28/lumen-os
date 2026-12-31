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

#pragma once

#include "window.h"

// Lumen fork: home screen dashboard (flight timer, timer 2 and telemetry cards)
class LumenHome : public Window
{
 public:
  explicit LumenHome(Window* parent);

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "LumenHome"; }
#endif

  void refresh();

 protected:
  static constexpr int STAT_COUNT = 4;

  lv_obj_t* modelLabel = nullptr;
  lv_obj_t* txVoltLabel = nullptr;
  lv_obj_t* clockLabel = nullptr;
  lv_obj_t* timerValue = nullptr;
  lv_obj_t* timerLimitLabel = nullptr;
  lv_obj_t* timerBarTrack = nullptr;
  lv_obj_t* timerBarFill = nullptr;
  lv_obj_t* timer2Label = nullptr;
  lv_obj_t* timer2Value = nullptr;
  lv_obj_t* statValue[STAT_COUNT] = {};
  lv_obj_t* modeChip = nullptr;
  lv_obj_t* modeLabel = nullptr;

  int8_t sensorIdx[STAT_COUNT] = {-1, -1, -1, -1};
  uint32_t lastSensorScan = 0;
  int lastPct = -1;
  bool lastModeActive = false;

  void build();
  void setText(lv_obj_t* label, const char* text);
  void updateSensor(int card, const char* text, bool available, bool accent);
};
