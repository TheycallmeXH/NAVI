#pragma once
#include <array>

namespace navi
{
/*  Device-specific behaviour beyond EQ. Every field is 0 when unused. */
struct Fx
{
    float combMs = 0, combFb = 0, combMix = 0;   // short resonant tube / horn / cavity
    float echoMs = 0, echo = 0;                  // room / hybrid / street reflection
    float fade = 0, fadeHz = 0.3f;               // slow random amplitude fading (QSB)
    float whistle = 0, whistleHz = 1000.0f;      // heterodyne whistle between carriers
    float buzz = 0;                              // GSM TDMA 217 Hz burst interference
    float dip = 0, dipRate = 0;                  // loose-contact level dips
    float watery = 0;                            // transform-codec "musical noise" band holes
    float gate = 0, gateThrDb = -42.0f, gateBurst = 0;   // VOX / squelch
    float rumble = 0;                            // low-frequency environment
};

struct Model
{
    const char* name;      // display name
    const char* info;      // one-line technical spec
    const char* kana;      // Japanese kanji tag
    float hp, lp;
    float b1f, b1g, b1q;
    float b2f, b2g, b2q;
    float shelfHz, shelfDb;
    float drive, bias, hard, squeeze;
    float codecRate, codecBits;
    int   codecKind;       // 0 = mu-law (G.711), 1 = linear PCM, 2 = CVSD (1-bit delta)
    float noise, hissP, humP, carbonP, hissCut, duck;
    float dust, crackleP, glitchP;
    float outDb;
    Fx    fx;
};

inline constexpr int numModels = 12;
inline constexpr int defaultModelIndex = 10; // NAVI

inline constexpr std::array<Model, numModels> models {{
    { "LANDLINE",  "PSTN  300-3400Hz  CARBON MIC  HYBRID",  "電話",    300, 3400, 1800, 4.0f, 1.2f,  600, 2.0f, 1.0f, 2600, 1.0f, 0.25f, 0.15f, 0.20f, 0.45f,  8000,  8.0f, 0, 0.25f, 0.6f, 0.4f, 0.5f, 3200, 0.0f, 0.4f, 1.0f, 0.15f, 0.0f,
      Fx { .echoMs = 28.0f, .echo = 0.07f } },
    { "ROTARY",    "BAKELITE 1950  DIAL HANDSET  TUBE",    "黒電話",  380, 2800, 1400, 7.0f, 2.2f, 2400, 3.0f, 1.6f, 2000, 0.0f, 0.45f, 0.25f, 0.10f, 0.50f,  8000,  8.0f, 0, 0.35f, 0.5f, 0.6f, 0.7f, 2600, 0.0f, 0.5f, 1.0f, 0.20f, 0.0f,
      Fx { .combMs = 0.42f, .combFb = 0.40f, .combMix = 0.55f, .echoMs = 11.0f, .echo = 0.05f } },
    { "PAYPHONE",  "COIN BOX  STREET  LOOSE CONTACT",      "公衆電話",350, 3000, 1000, 6.0f, 1.6f, 2200, 3.0f, 1.4f, 2400, 0.0f, 0.50f, 0.10f, 0.35f, 0.55f,  8000,  8.0f, 0, 0.40f, 0.6f, 0.5f, 0.4f, 2800, 0.0f, 0.5f, 1.0f, 0.25f, 0.0f,
      Fx { .echoMs = 9.0f, .echo = 0.12f, .dip = 0.75f, .dipRate = 1.3f, .rumble = 0.9f } },
    { "GSM 2G",    "MOBILE  8kHz VOCODER  217Hz BUZZ",     "携帯",    250, 3600, 2800, 2.0f, 1.0f, 1200, 1.5f, 1.0f, 3000, 0.0f, 0.10f, 0.00f, 0.00f, 0.60f,  8000,  9.0f, 1, 0.12f, 0.8f, 0.0f, 0.0f, 3400, 0.3f, 0.5f, 0.3f, 1.0f,  0.0f,
      Fx { .buzz = 1.0f, .watery = 0.55f } },
    { "VOIP",      "WIDEBAND IP  16kHz  PACKET LOSS",      "回線",    100, 7000, 3500, 2.0f, 1.0f,  300, 1.0f, 0.8f, 5000, 1.0f, 0.05f, 0.00f, 0.00f, 0.40f, 16000, 10.0f, 1, 0.08f, 0.9f, 0.0f, 0.0f, 6000, 0.2f, 0.5f, 0.2f, 1.0f,  0.0f,
      Fx { .watery = 0.75f } },
    { "SMARTPHONE","MICRO SPEAKER  CAVITY  CONE DISTORTION","画面",    550, 6500, 1800, 8.0f, 3.0f, 3600, 5.0f, 2.0f, 5000, 2.0f, 0.55f, 0.00f, 0.30f, 0.55f, 16000, 12.0f, 1, 0.04f, 1.0f, 0.0f, 0.0f, 6000, 0.0f, 0.2f, 0.2f, 0.6f,  0.0f,
      Fx { .combMs = 0.22f, .combFb = 0.35f, .combMix = 0.40f, .watery = 0.30f } },
    { "WALKIE",    "TWO-WAY RADIO  SQUELCH  WEAK SIGNAL",  "無線",    450, 2600, 1600, 6.0f, 2.0f, 2500, 4.0f, 1.6f, 2200, 0.0f, 0.60f, 0.10f, 0.50f, 0.80f,  8000,  8.0f, 0, 0.40f, 0.9f, 0.0f, 0.2f, 3600, 0.8f, 0.6f, 1.0f, 0.25f, 0.0f,
      Fx { .fade = 0.16f, .fadeHz = 0.50f, .dip = 0.18f, .dipRate = 0.5f, .gate = 0.30f, .gateThrDb = -52.0f, .gateBurst = 0.0f, .rumble = 0.05f } },
    { "MEGAPHONE", "BULLHORN  HORN TUBE  CITY SLAPBACK",   "拡声器",  600, 4200, 1500, 9.0f, 2.5f, 3000, 6.0f, 2.0f, 2500, 0.0f, 0.80f, 0.00f, 0.80f, 0.75f, 12000,  9.0f, 1, 0.10f, 0.8f, 0.3f, 0.0f, 4000, 0.0f, 0.2f, 0.8f, 0.2f,  0.0f,
      Fx { .combMs = 1.6f, .combFb = 0.50f, .combMix = 0.60f, .echoMs = 96.0f, .echo = 0.22f, .rumble = 0.35f } },
    { "AM RADIO",  "MEDIUM WAVE  FADING  HETERODYNE",      "電波",     90, 4800, 2500, 3.0f, 1.0f,  800, 2.0f, 0.9f, 3500, 0.0f, 0.35f, 0.05f, 0.15f, 0.70f, 12000, 10.0f, 1, 0.60f, 0.8f, 0.4f, 0.0f, 4600, 0.4f, 0.9f, 1.0f, 0.2f,  0.0f,
      Fx { .fade = 0.75f, .fadeHz = 0.33f, .whistle = 0.60f, .whistleHz = 1000.0f, .dip = 0.30f, .dipRate = 0.4f, .rumble = 0.20f } },
    { "INTERCOM",  "DOOR ENTRY  HORN TWEETER  LOBBY",      "呼出",    400, 3000, 1200, 8.0f, 3.5f, 2400, 4.0f, 1.8f, 2500, 0.0f, 0.55f, 0.05f, 0.60f, 0.60f,  8000,  8.0f, 0, 0.30f, 0.5f, 0.8f, 0.3f, 2800, 0.0f, 0.3f, 0.9f, 0.2f,  0.0f,
      Fx { .combMs = 2.4f, .combFb = 0.45f, .combMix = 0.50f, .echoMs = 38.0f, .echo = 0.12f, .dip = 0.40f, .dipRate = 0.5f } },
    { "NAVI",      "WIRED  1998 SOUND CARD  METAL RESONANCE","接続",  120, 5500,  900, 3.0f, 1.2f, 3200, 2.0f, 1.0f, 4000, 1.0f, 0.20f, 0.00f, 0.10f, 0.30f, 11025,  8.0f, 1, 0.20f, 0.6f, 0.5f, 0.0f, 5000, 0.0f, 0.45f,0.6f, 0.75f, 0.0f,
      Fx { .combMs = 1.1f, .combFb = 0.55f, .combMix = 0.50f, .echoMs = 60.0f, .echo = 0.08f, .watery = 0.40f } },
    { "TACTICAL",  "MIL RADIO  CVSD 16kbps  VOX SQUELCH",  "戦術無線",300, 3000, 1700, 4.0f, 1.4f,  900, 2.5f, 1.0f, 2600, 0.0f, 0.40f, 0.00f, 0.55f, 0.85f, 16000,  7.0f, 2, 0.14f, 0.9f, 0.0f, 0.0f, 3000, 0.3f, 0.35f, 0.2f, 1.0f, 0.0f,
      Fx { .fade = 0.12f, .fadeHz = 0.40f, .watery = 0.20f, .gate = 1.0f, .gateThrDb = -44.0f, .gateBurst = 0.0f } },
}};
} // namespace navi
