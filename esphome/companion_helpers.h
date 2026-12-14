#pragma once
// Fonctions d'aide pour l'affichage Companion Shelly (ESPHome)
#include <cmath>
#include <string>
#include "esphome/core/color.h"
#include "esphome/components/display/display.h"

namespace companion {

using esphome::Color;
using esphome::display::Display;

// Couleurs reprises du code Arduino (RGB565 -> RGB888)
static const Color C_DARK(16, 20, 16);       // color0
static const Color C_GREEN(0, 255, 0);       // color1
static const Color C_ORANGE(255, 182, 0);    // color4
static const Color C_RED(255, 0, 0);         // color5
static const Color C_YELLOW(255, 255, 0);    // color9
static const Color C_SKY(16, 218, 213);      // color8
static const Color C_NAVY(0, 0, 123);        // FOND_BLEU
static const Color C_WHITEBG(230, 227, 230); // FOND_BLANC
static const Color C_REDBG(189, 0, 0);       // FOND_ROUGE
static const Color C_GREY(128, 128, 128);
static const Color C_DGREY(70, 70, 70);
static const Color C_BLACK(0, 0, 0);
static const Color C_WHITE(255, 255, 255);
static const Color C_CYAN(0, 255, 255);
static const Color C_GOLD(255, 215, 0);

// 0 = inconnu, 1 = bleu, 2 = blanc, 3 = rouge (accepte BLUE/bleu, WHITE/blanc, RED/rouge)
inline int tempo_code(const std::string &s) {
  std::string l;
  for (char c : s) l += (char) tolower((unsigned char) c);
  if (l.find("red") != std::string::npos || l.find("rouge") != std::string::npos) return 3;
  if (l.find("white") != std::string::npos || l.find("blanc") != std::string::npos) return 2;
  if (l.find("blue") != std::string::npos || l.find("bleu") != std::string::npos) return 1;
  return 0;
}

// 1234 -> "1 234"
inline std::string milliers(int n) {
  std::string s = std::to_string(std::abs(n));
  std::string r;
  int c = 0;
  for (int i = (int) s.size() - 1; i >= 0; i--) {
    r.insert(r.begin(), s[i]);
    if (++c % 3 == 0 && i > 0) r.insert(r.begin(), ' ');
  }
  if (n < 0) r.insert(r.begin(), '-');
  return r;
}

// Rectangle aux coins coupés (approximation des RoundRect de TFT_eSPI)
inline void rr(Display &it, int x, int y, int w, int h, Color c) {
  it.horizontal_line(x + 2, y, w - 4, c);
  it.horizontal_line(x + 2, y + h - 1, w - 4, c);
  it.vertical_line(x, y + 2, h - 4, c);
  it.vertical_line(x + w - 1, y + 2, h - 4, c);
  it.line(x, y + 2, x + 2, y, c);
  it.line(x + w - 3, y, x + w - 1, y + 2, c);
  it.line(x, y + h - 3, x + 2, y + h - 1, c);
  it.line(x + w - 3, y + h - 1, x + w - 1, y + h - 3, c);
}

struct Bars {
  int n;
  bool half;
};

// Même logique que l'original : 9 barres, demi-barre haute si arrondi par défaut
inline Bars calc_bars(float valeur, int ecart) {
  if (ecart < 1) ecart = 1;
  Bars b{(int) roundf(valeur / ecart), false};
  if (b.n * ecart < valeur && b.n < 9) {
    b.half = true;
    b.n += 1;
  }
  if (b.n > 9) b.n = 9;
  if (b.n < 0) b.n = 0;
  return b;
}

// Bargraph vertical : 9 barres de 20x4 px espacées de 5 px, la 1re en bas (ybase)
inline void draw_bars(Display &it, int x, int ybase, Bars b, Color on) {
  for (int i = 0; i < 9; i++) it.filled_rectangle(x, ybase - i * 5, 20, 4, C_DARK);
  for (int i = 0; i < b.n; i++) it.filled_rectangle(x, ybase - i * 5, 20, 4, on);
  if (b.half && b.n > 0) it.filled_rectangle(x, ybase - (b.n - 1) * 5, 20, 2, C_DARK);
}

}  // namespace companion
