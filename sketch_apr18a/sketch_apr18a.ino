#include <FastLED.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <IRremote.hpp>
#include <I2C_RTC.h>

#define IR_RECEIVE_PIN 4
#define NUM_LEDS 110

#define FRAME_UPDATE_MS 200
#define RTC_POLL_MS 1000
#define START_ANIM_MS 2000

#define WHITE 0x141414
#define CELTIC_BLUE 0x1512c9
#define SANDY_BROWN 0xa64f03
#define GREEN 0x45cb85
#define VIOLET 0x820263

#define REMOTE_ZERO 3910598400
#define REMOTE_ONE 4077715200
#define REMOTE_TWO 3877175040
#define REMOTE_THREE 2707357440
#define REMOTE_FOUR 4144561920
#define REMOTE_FIVE 3810328320
#define REMOTE_SIX 2774204160
#define REMOTE_SEVEN 3175284480
#define REMOTE_EIGHT 2907897600
#define REMOTE_NINE 3041591040

#define REMOTE_UP 4127850240
#define REMOTE_DOWN 4161273600
#define REMOTE_OFF 3125149440

#define IS_REPEAT IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT

using namespace std;

uint32_t COLORS[] = { WHITE, SANDY_BROWN, CELTIC_BLUE, GREEN, VIOLET };

CRGB colorFromInt(uint32_t c) {
  uint8_t r = (c >> 16) & 0xFF;
  uint8_t g = (c >> 8) & 0xFF;
  uint8_t b = c & 0xFF;
  return CRGB(r, g, b);
}


struct Word {
  const uint8_t* leds;
  uint8_t length;
};

const uint8_t ES_IST[]    = {0, 1, 3, 4, 5};
const uint8_t NACH[]      = {33, 34, 35, 36};
const uint8_t VOR[]       = {41, 42, 43};

const uint8_t VIERTEL[]   = {26, 27, 28, 29, 30, 31, 32};
const uint8_t ZWANZIG[]   = {11, 12, 13, 14, 15, 16, 17};
const uint8_t HALB[]      = {44, 45, 46, 47};
const uint8_t FUNF_OBEN[] = {7, 8, 9, 10};
const uint8_t ZEHN_OBEN[] = {18, 19, 20, 21};

const uint8_t EINS[]   = {62, 63, 64, 65};
const uint8_t ZWEI[]   = {55, 56, 57, 58};
const uint8_t DREI[]   = {66, 67, 68, 69};
const uint8_t VIER[]   = {73, 74, 75, 76};
const uint8_t FUNF[]   = {51, 52, 53, 54};
const uint8_t SECHS[]  = {83, 84, 85, 86, 87};
const uint8_t SIEBEN[] = {88, 89, 90, 91, 92, 93};
const uint8_t ACHT[]   = {77, 78, 79, 80};
const uint8_t NEUN[]   = {106, 105, 104, 103};
const uint8_t ZEHN[]   = {106, 107, 108, 109};
const uint8_t ELF[]    = {49, 50, 51};
const uint8_t ZWOLF[]  = {94, 95, 96, 97, 98};

const uint8_t UHR[]    = {99, 100, 101};

const Word WORD_ES_IST    = {ES_IST,    sizeof(ES_IST)/sizeof(ES_IST[0])};
const Word WORD_NACH      = {NACH,      sizeof(NACH)/sizeof(NACH[0])};
const Word WORD_VOR       = {VOR,       sizeof(VOR)/sizeof(VOR[0])};
const Word WORD_VIERTEL   = {VIERTEL,   sizeof(VIERTEL)/sizeof(VIERTEL[0])};
const Word WORD_ZWANZIG   = {ZWANZIG,   sizeof(ZWANZIG)/sizeof(ZWANZIG[0])};
const Word WORD_HALF      = {HALB,      sizeof(HALB)/sizeof(HALB[0])};
const Word WORD_FFUNF     = {FUNF_OBEN, sizeof(FUNF_OBEN)/sizeof(FUNF_OBEN[0])};
const Word WORD_ZEHN_OBEN = {ZEHN_OBEN, sizeof(ZEHN_OBEN)/sizeof(ZEHN_OBEN[0])};

const Word WORD_EINS   = {EINS,   sizeof(EINS)/sizeof(EINS[0])};
const Word WORD_ZWEI   = {ZWEI,   sizeof(ZWEI)/sizeof(ZWEI[0])};
const Word WORD_DREI   = {DREI,   sizeof(DREI)/sizeof(DREI[0])};
const Word WORD_VIER   = {VIER,   sizeof(VIER)/sizeof(VIER[0])};
const Word WORD_FUNF   = {FUNF,   sizeof(FUNF)/sizeof(FUNF[0])};
const Word WORD_SECHS  = {SECHS,  sizeof(SECHS)/sizeof(SECHS[0])};
const Word WORD_SIEBEN = {SIEBEN, sizeof(SIEBEN)/sizeof(SIEBEN[0])};
const Word WORD_ACHT   = {ACHT,   sizeof(ACHT)/sizeof(ACHT[0])};
const Word WORD_NEUN   = {NEUN,   sizeof(NEUN)/sizeof(NEUN[0])};
const Word WORD_ZEHN   = {ZEHN,   sizeof(ZEHN)/sizeof(ZEHN[0])};
const Word WORD_ELF    = {ELF,    sizeof(ELF)/sizeof(ELF[0])};
const Word WORD_ZWOLF  = {ZWOLF,  sizeof(ZWOLF)/sizeof(ZWOLF[0])};

const Word WORD_UHR    = {UHR,    sizeof(UHR)/sizeof(UHR[0])};

const Word HOURS[12] = {
  WORD_EINS, WORD_ZWEI, WORD_DREI, WORD_VIER,
  WORD_FUNF, WORD_SECHS, WORD_SIEBEN, WORD_ACHT,
  WORD_NEUN, WORD_ZEHN, WORD_ELF, WORD_ZWOLF
};

const Word MIN_FFUNF   = WORD_FFUNF;
const Word MIN_ZEHN_OB = WORD_ZEHN_OBEN;
const Word MIN_VIERTEL = WORD_VIERTEL;
const Word MIN_ZWANZIG = WORD_ZWANZIG;
const Word MIN_HALB    = WORD_HALF;
const Word MIN_VOR     = WORD_VOR;
const Word MIN_NACH    = WORD_NACH;

CRGB leds[NUM_LEDS];

uint8_t approxMins[] = {0, 5, 10, 15, 20, 30, 40, 45, 50, 60};

uint8_t CLOCK_COLOR_INDEX = 0;
bool CLOCK_OFF = false;


unsigned long lastFrameMillis = 0;
unsigned long lastRTCMillis = 0;
unsigned long startMillis = 0;

static DS1307 RTC;

void checkIRInput(uint32_t signal);


void setLedColorIndex(uint8_t idx, uint8_t colorIndex) {
  if (idx >= NUM_LEDS) return;
  leds[idx] = colorFromInt(COLORS[colorIndex % (sizeof(COLORS)/sizeof(COLORS[0]))]);
}

void showWord(const Word &w, uint8_t colorIndex = 0) {
  for (uint8_t i = 0; i < w.length; ++i) {
    uint8_t ledIdx = w.leds[i];
    if (ledIdx < NUM_LEDS) {
      setLedColorIndex(ledIdx, colorIndex);
    }
  }
}

void clearFrame() {
  for (int i = 0; i < NUM_LEDS; ++i) leds[i] = CRGB::Black;
}

uint8_t approxMin(int minute) {
  uint8_t _min = 60;
  uint8_t out = 0;
  for (size_t i = 0; i < sizeof(approxMins)/sizeof(approxMins[0]); i++) {
    uint8_t diff = abs((int)approxMins[i] - minute);
    if (diff < _min) {
      _min = diff;
      out = approxMins[i];
    }
  }
  return out;
}

void showHourSafe(int hourNum) {
  if (hourNum < 1) hourNum = 1;
  if (hourNum > 12) hourNum = ((hourNum - 1) % 12) + 1;
  showWord(HOURS[hourNum - 1], CLOCK_COLOR_INDEX);
}

void renderFrame(uint8_t hours, uint8_t minutes) {
  if (CLOCK_OFF) {
    clearFrame();
    FastLED.show();
    return;
  }

  clearFrame();

  uint8_t appMin = approxMin(minutes);

  // static word "ES IST"
  showWord(WORD_ES_IST, CLOCK_COLOR_INDEX);

  int hour = hours % 12;
  if (hour == 0) hour = 12;

  switch (appMin) {
    case 0:
      showHourSafe(hour);
      showWord(WORD_UHR, CLOCK_COLOR_INDEX);
      break;
    case 60:
      showHourSafe(hour + 1);
      showWord(WORD_UHR, CLOCK_COLOR_INDEX);
      break;
    case 5:
      showWord(MIN_FFUNF, CLOCK_COLOR_INDEX);
      showWord(MIN_NACH, CLOCK_COLOR_INDEX);
      showHourSafe(hour);
      break;
    case 10:
      showWord(MIN_ZEHN_OB, CLOCK_COLOR_INDEX);
      showWord(MIN_NACH, CLOCK_COLOR_INDEX);
      showHourSafe(hour);
      break;
    case 15:
      showWord(MIN_VIERTEL, CLOCK_COLOR_INDEX);
      showWord(MIN_NACH, CLOCK_COLOR_INDEX);
      showHourSafe(hour);
      break;
    case 20:
      showWord(MIN_ZWANZIG, CLOCK_COLOR_INDEX);
      showWord(MIN_NACH, CLOCK_COLOR_INDEX);
      showHourSafe(hour);
      break;
    case 30:
      showWord(MIN_HALB, CLOCK_COLOR_INDEX);
      showHourSafe(hour + 1);
      break;
    case 40:
      showWord(MIN_ZWANZIG, CLOCK_COLOR_INDEX);
      showWord(MIN_VOR, CLOCK_COLOR_INDEX);
      showHourSafe(hour + 1);
      break;
    case 45:
      showWord(MIN_VIERTEL, CLOCK_COLOR_INDEX);
      showWord(MIN_VOR, CLOCK_COLOR_INDEX);
      showHourSafe(hour + 1);
      break;
    case 50:
      showWord(MIN_ZEHN_OB, CLOCK_COLOR_INDEX);
      showWord(MIN_VOR, CLOCK_COLOR_INDEX);
      showHourSafe(hour + 1);
      break;
    default:
      showHourSafe(hour);
      break;
  }

  FastLED.show();
}


uint8_t newTime[4] = {255,255,255,255};

void resetTimeArr() {
  for (int i = 0; i < 4; i++) newTime[i] = 255;
}

void insertToNewTime(uint8_t newInt) {
  uint8_t * ptr = newTime;
  uint8_t count = 0;
  while (*ptr != 255 && count < 4) { ptr++; count++; }
  if (count < 4) {
    *ptr = newInt;
  }
  if (count == 3) {
    uint8_t newHour = newTime[0] * 10 + newTime[1];
    uint8_t newMinute = newTime[2] * 10 + newTime[3];
    if (newHour <= 23 && newMinute <= 59) {
      Serial.println("New time set!");
      Serial.println(newHour);
      Serial.println(newMinute);
      RTC.setTime(newHour, newMinute, 0);
    } else {
      Serial.println("Ungültige Zeit");
    }
    resetTimeArr();
  }
}

void checkIRInput(uint32_t signal) {
  switch (signal) {
    case REMOTE_ZERO: insertToNewTime(0); break;
    case REMOTE_ONE: insertToNewTime(1); break;
    case REMOTE_TWO: insertToNewTime(2); break;
    case REMOTE_THREE: insertToNewTime(3); break;
    case REMOTE_FOUR: insertToNewTime(4); break;
    case REMOTE_FIVE: insertToNewTime(5); break;
    case REMOTE_SIX: insertToNewTime(6); break;
    case REMOTE_SEVEN: insertToNewTime(7); break;
    case REMOTE_EIGHT: insertToNewTime(8); break;
    case REMOTE_NINE: insertToNewTime(9); break;
    case REMOTE_UP:
      CLOCK_COLOR_INDEX = (CLOCK_COLOR_INDEX + 1) % (sizeof(COLORS)/sizeof(COLORS[0]));
      Serial.print("ColorIndex -> "); Serial.println(CLOCK_COLOR_INDEX);
      break;
    case REMOTE_DOWN:
      if (CLOCK_COLOR_INDEX == 0) CLOCK_COLOR_INDEX = (sizeof(COLORS)/sizeof(COLORS[0])) - 1;
      else CLOCK_COLOR_INDEX--;
      Serial.print("ColorIndex -> "); Serial.println(CLOCK_COLOR_INDEX);
      break;
    case REMOTE_OFF:
      CLOCK_OFF = !CLOCK_OFF;
      Serial.print("Clock off -> "); Serial.println(CLOCK_OFF);
      break;
    default:
      break;
  }
}


void setup() {
  Serial.begin(9600);
  Serial.println("Refactored Wordclock starting...");

  RTC.begin();

  FastLED.addLeds<NEOPIXEL, 6>(leds, NUM_LEDS);
  FastLED.clear(true);

  pinMode(IR_RECEIVE_PIN, INPUT);

  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);

  startMillis = millis();
  unsigned long now = startMillis;
  while (millis() - now < START_ANIM_MS) {
    // simple wipe using millis
    uint16_t t = (millis() - now) % NUM_LEDS;
    clearFrame();
    for (int i = 0; i <= t; ++i) leds[i] = colorFromInt(COLORS[(i/10) % (sizeof(COLORS)/sizeof(COLORS[0]))]);
    FastLED.show();
    delay(150);
  }

  clearFrame();
  FastLED.show();

  lastFrameMillis = millis();
  lastRTCMillis = 0;
  resetTimeArr();
}

void loop() {
  unsigned long now = millis();

  if (IrReceiver.decode()) {
    uint32_t data = IrReceiver.decodedIRData.decodedRawData;
    if (!(IS_REPEAT) && data != 0) {
      Serial.print("IR: "); Serial.println(data);
      checkIRInput(data);
    }
    IrReceiver.resume();
  }

  if (now - lastRTCMillis >= RTC_POLL_MS) {
    lastRTCMillis = now;
    uint8_t hours = RTC.getHours();
    uint8_t minutes = RTC.getMinutes();
    renderFrame(hours, minutes);
  }

  if (now - lastFrameMillis >= FRAME_UPDATE_MS) {
    lastFrameMillis = now;

  }

}
