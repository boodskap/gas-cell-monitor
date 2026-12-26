// Turns the current of a gas cell into a level, an alarm and faults, and decides when to beep. Plain
// C++ without Arduino, so that it can be tested on a computer. Times are in milliseconds, currents in
// picoamperes (pA). A current counts as positive when the gas makes it, whichever way it flows.
#pragma once
#include <math.h>
#include <stdint.h>

namespace gas {

constexpr uint32_t kSecond = 1000, kMinute = 60000;
constexpr uint32_t kSettle = 5 * kMinute;      // a cell needs a while after power-up or a change
constexpr uint32_t kClearAfter = kMinute;      // good for this long before the alarm ends
constexpr uint32_t kFaultAfter = 2 * kMinute;
constexpr uint32_t kHush = 5 * kMinute;        // how long the button silences an alarm
constexpr uint32_t kIgnore = 30 * kSecond;     // after a test pulse, which disturbs the cell
constexpr uint32_t kMostIgnore = 3 * kMinute;  // but never longer than this without a fresh look

// ---------- The four gases ----------

// The numbers of the setting gas_type
enum Type : uint8_t { kNoType = 0, kAmmonia = 1, kHydrogenSulfide = 2, kChlorine = 3, kOxygen = 4 };

struct Kind {
  int8_t direction;       // 1: the gas pushes the amplifier's output up. -1: down
  float leastSpan, mostSpan;  // pA for each ppm. A cell outside this is worn out, or not this gas
  float limit;            // first alarm level, ppm
  float leastLimit, mostLimit;  // the setting can't leave these, ppm
  float range;            // what the cells are made for, ppm
  float shownFrom;        // less than this is within the error, and shown as 0
  float mostZero;         // a clean-air reading above this is not taken as zero, ppm
};

// Limits, from the USA's workplace rules: first level = NIOSH's recommended limit (ammonia 25 ppm over
// a working day, hydrogen sulfide 10 ppm and chlorine 0.5 ppm as ceilings). Highest level = OSHA's
// limit (50, 20 and 1 ppm). Spans are wide enough for the cells of several makers: see the README.
// Oxygen has its own two limits, below, and its ppm are ten thousandths of a percent.
inline const Kind& kindOf(uint8_t type) {
  static const Kind kinds[5] = {
      {1, 0, 0, 0, 0, 0, 0, 0, 0},
      {1, 10000, 250000, 25, 5, 50, 100, 1, 4},
      {1, 400000, 1700000, 10, 2, 20, 100, 0.5f, 1},
      {-1, 200000, 1300000, 0.5f, 0.3f, 1, 20, 0.1f, 0.2f},
      {-1, 300, 750, 0, 0, 0, 300000, 0, 0},
  };
  return kinds[type <= kOxygen ? type : 0];
}

inline bool believable(uint8_t type, float span) {
  const Kind& kind = kindOf(type);
  return type >= kAmmonia && type <= kOxygen && span >= kind.leastSpan && span <= kind.mostSpan;
}

constexpr float kAirPercent = 20.9f;
constexpr float kDeadPercent = 3;    // an oxygen cell below this has failed, or its wire is off. Or there is no oxygen
constexpr float kPpmPerPercent = 10000;

// ---------- What a cartridge remembers ----------

struct Card {
  uint8_t type = kNoType;
  int32_t span = 0;   // pA for each ppm, from the cell's certificate or a calibration
  int32_t zero = 0;   // pA in clean air
  bool usable() const { return believable(type, span); }
  bool sameCell(const Card& other) const { return type == other.type && span == other.span; }
};

// 16 bytes: a mark, the version, the type, span, zero, and a check over them
constexpr uint8_t kCardBytes = 16;

inline uint32_t checkOf(const uint8_t* bytes, uint8_t count) {  // CRC-32
  uint32_t crc = 0xFFFFFFFFu;
  for (uint8_t i = 0; i < count; i++) {
    crc ^= bytes[i];
    for (int bit = 0; bit < 8; bit++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
  }
  return ~crc;
}
inline void putNumber(uint8_t* to, uint32_t value) {
  for (int i = 0; i < 4; i++) to[i] = static_cast<uint8_t>(value >> 8 * i);
}
inline uint32_t getNumber(const uint8_t* from) {
  uint32_t value = 0;
  for (int i = 0; i < 4; i++) value |= static_cast<uint32_t>(from[i]) << 8 * i;
  return value;
}
inline void packCard(const Card& card, uint8_t* out) {
  out[0] = 'G';
  out[1] = 'C';
  out[2] = 1;
  out[3] = card.type;
  putNumber(out + 4, static_cast<uint32_t>(card.span));
  putNumber(out + 8, static_cast<uint32_t>(card.zero));
  putNumber(out + 12, checkOf(out, 12));
}
// A new or damaged memory gives an empty card, which is not usable.
inline Card unpackCard(const uint8_t* in) {
  Card card;
  if (in[0] != 'G' || in[1] != 'C' || in[2] != 1 || getNumber(in + 12) != checkOf(in, 12)) return card;
  card.type = in[3];
  card.span = static_cast<int32_t>(getNumber(in + 4));
  card.zero = static_cast<int32_t>(getNumber(in + 8));
  return card.usable() ? card : Card();
}

// ---------- Settings and cartridge ----------

// The gas and the span stand in the cartridge and also among the settings. This decides who is right.
// The cartridge wins whenever it is another one than last time, so that the numbers of the old cell
// can never get into a new one. A setting that somebody changes goes into the cartridge.
struct Pairing {
  Card seen;                       // what the cartridge said last time
  int32_t type = 0, span = 0;      // what the settings were last time
};
struct Choice { int32_t type, span; };
constexpr int32_t kSpanUnknown = 1;

// Returns true if something changed, and Pairing has to be saved. `write` is set when the settings
// have to go into the cartridge.
inline bool pairUp(Pairing& last, Choice& settings, const Card& card, bool& write) {
  write = false;
  if (!card.sameCell(last.seen)) {
    // Another cartridge, or its numbers were changed by a calibration
    if (card.usable()) settings = {card.type, card.span};
    else settings.span = kSpanUnknown;
  } else if (settings.type != last.type || settings.span != last.span) {
    // Another gas needs a new span too: the old number belongs to the other gas
    if (settings.type != last.type && settings.span == last.span) settings.span = kSpanUnknown;
    write = believable(static_cast<uint8_t>(settings.type), settings.span) && (settings.type != card.type || settings.span != card.span);
  } else {
    return false;
  }
  last.seen = card;
  last.type = settings.type;
  last.span = settings.span;
  return true;
}

// ---------- The watch ----------

enum class Fault : uint8_t {
  kNone,
  kElectronics,  // the converter does not answer, or the reference is wrong
  kNoCartridge,
  kNotSetUp,     // no gas and span, or the settings do not match the cartridge
  kNoCell,       // it does not answer a test pulse, or the electrode's voltage runs away
  kNegative,     // a current the wrong way
};

// True once a condition has lasted long enough.
class Lasting {
 public:
  bool operator()(bool condition, uint32_t now, uint32_t longEnough) {
    if (!condition) return running_ = false;
    if (!running_) since_ = now;
    running_ = true;
    return now - since_ >= longEnough;
  }
 private:
  bool running_ = false;
  uint32_t since_ = 0;
};

struct Limits {
  float gasPpm;               // the setting high_gas_ppb / 1000
  float lowOxygen, highOxygen;  // percent
};

inline float within(float value, float least, float most) { return value < least ? least : value > most ? most : value; }

class Watch {
 public:
  void begin(uint32_t now) { startedAt_ = freshAt_ = now; }

  // Another cartridge, or new numbers in it. The cell has to settle after a change of cartridge.
  void use(const Card& card, bool settleAgain, uint32_t now) {
    card_ = card;
    if (!settleAgain) return;
    begin(now);
    settled_ = noCell_ = false;
    misses_ = 0;
    looks_ = 0;
  }

  void disturbed(uint32_t now) {
    disturbedAt_ = now;
    disturbed_ = true;
  }

  // One look every few seconds. amps: current through the feedback resistor in pA, positive when the
  // output is above the reference side. outOfRange: the converter or the amplifier is at its end.
  void look(float picoamps, bool outOfRange, const Limits& limits, uint32_t now) {
    if (!settled_) {
      settled_ = now - startedAt_ >= kSettle;
      if (!settled_) return;
    }
    if (disturbed_ && now - disturbedAt_ >= kIgnore) disturbed_ = false;
    if (!disturbed_ || now - freshAt_ >= kMostIgnore) {
      freshAt_ = now;
      current_ = picoamps * kindOf(card_.type).direction;
      remember(current_);
      over_ = outOfRange && current_ > 0;
    }
    if (!card_.usable()) return;
    const Kind& kind = kindOf(card_.type);
    ppm_ = over_ ? kind.range : fminf((current_ - card_.zero) / card_.span, kind.range);
    bool bad, good, loud;
    if (card_.type == kOxygen) {
      const float low = within(limits.lowOxygen, 18, kAirPercent - 0.5f), high = within(limits.highOxygen, kAirPercent + 0.5f, 25);
      const float percent = this->percent();
      bad = percent < low || percent > high;
      good = percent >= low + 0.2f && percent <= high - 0.2f;
      loud = percent < low - 1.5f || percent > high + 1.5f;
      worse_ = fabsf(percent - kAirPercent) >= 2 * fabsf(hushedAtLevel_ - kAirPercent);
      failing_ = percent < kDeadPercent;
    } else {
      const float limit = within(limits.gasPpm, kind.leastLimit, kind.mostLimit);
      bad = ppm_ >= limit;
      good = ppm_ < 0.8f * limit;
      loud = ppm_ >= 2 * limit;
      worse_ = ppm_ >= 1.5f * hushedAtLevel_;
      negativeFault_ = negative_(ppm_ <= -0.4f * kind.limit, now, kFaultAfter);
    }
    loud_ = loud;
    badLooks_ = bad ? badLooks_ + (badLooks_ < 2) : 0;
    if (!alarm_) {
      alarm_ = badLooks_ >= 2;  // two in a row, so that one disturbed look does not sound it
      if (alarm_) good_(false, now, 0);
    } else if (good_(good, now, kClearAfter)) {
      alarm_ = hushed_ = false;
    }
    if (hushed_ && (now - hushedAt_ >= kHush || loud_ || worse_)) hushed_ = false;
  }

  // One miss may be chance, so it takes two in a row.
  void tested(bool answered) {
    misses_ = answered ? 0 : misses_ < 2 ? misses_ + 1 : 2;
    noCell_ = misses_ >= 2;
  }
  // Whether the voltage of the counter electrode is where a working cell keeps it
  void steered(bool inRange) { lost_ = inRange ? 0 : lost_ < 2 ? lost_ + 1 : 2; }
  // Whether the converter answered, and whether the reference is where its two resistors put it
  void converter(bool answered) { silent_ = answered ? 0 : silent_ < 2 ? silent_ + 1 : 2; }
  void reference(bool good) { astray_ = good ? 0 : astray_ < 2 ? astray_ + 1 : 2; }
  void cartridge(bool present, bool matches) {
    present_ = present;
    unmatched_ = matches ? 0 : unmatched_ < 6 ? unmatched_ + 1 : 6;  // half a minute, because the radio may be busy
  }

  bool settled() const { return settled_; }
  bool alarm() const { return alarm_; }
  bool hushed() const { return hushed_; }
  const Card& card() const { return card_; }
  float ppm() const { return ppm_; }
  float percent() const { return ppm_ / kPpmPerPercent; }
  bool missedOne() const { return misses_ > 0; }
  Fault fault() const {
    if (silent_ >= 2 || astray_ >= 2) return Fault::kElectronics;
    if (!present_) return Fault::kNoCartridge;
    if (!card_.usable() || unmatched_ >= 6) return Fault::kNotSetUp;
    if (noCell_ || lost_ >= 2 || (settled_ && failing_ && card_.type == kOxygen)) return Fault::kNoCell;
    return negativeFault_ && card_.type != kOxygen ? Fault::kNegative : Fault::kNone;
  }
  bool hasLevel() const { return settled_ && fault() == Fault::kNone; }
  // The level to report, in ppm or in percent of oxygen. Only if hasLevel().
  float shown() const {
    if (card_.type == kOxygen) return percent();
    return ppm_ < kindOf(card_.type).shownFrom ? 0 : ppm_;
  }

  void hush(uint32_t now) {
    if (!alarm_) return;
    // Nothing measures any more, so nothing else could ever end this alarm. The fault goes on chirping.
    const Fault why = fault();
    if (why == Fault::kNoCartridge || why == Fault::kElectronics) {
      alarm_ = hushed_ = false;
      return;
    }
    if (loud_) return;
    hushed_ = true;
    hushedAt_ = now;
    hushedAtLevel_ = card_.type == kOxygen ? percent() : ppm_;
  }

  // ---------- Zero and calibration ----------

  // Clean air: takes the present current as zero, or as 20.9 % for oxygen. Returns false, and changes
  // nothing, if the reading is too far off: the air may not be clean, or the cell is worn out.
  bool cleanAir(Card& out) const {
    if (!hasLevel() || alarm_ || !steady(0.04f)) return false;
    out = card_;
    if (card_.type == kOxygen) {
      const float span = mean() / (kAirPercent * kPpmPerPercent);
      if (!believable(kOxygen, span) || fabsf(span / card_.span - 1) > 0.1f) return false;
      out.span = lroundf(span);
      return true;
    }
    if (fabsf(mean()) > kindOf(card_.type).mostZero * card_.span) return false;
    out.zero = lroundf(mean());
    return true;
  }

  // A known gas at the cell. ppm: how much. Returns false if the span would not be believable.
  bool calibrate(float ppm, Card& out) const {
    if (!hasLevel() || !steady(0.01f) || ppm <= 0 || ppm > kindOf(card_.type).range) return false;
    out = card_;
    const float span = (mean() - card_.zero) / ppm;
    if (!believable(card_.type, span)) return false;
    out.span = lroundf(span);
    return true;
  }

  // The last minute's looks lie close together: within this share of their mean, or within the noise.
  bool steady(float share) const {
    if (looks_ < kLooks) return false;
    float least = recent_[0], most = recent_[0];
    for (const float one : recent_) {
      least = fminf(least, one);
      most = fmaxf(most, one);
    }
    const Kind& kind = kindOf(card_.type);
    return most - least <= fmaxf(share * fabsf(mean()), 0.2f * kind.mostZero * card_.span);
  }

 private:
  static constexpr uint8_t kLooks = 12;
  void remember(float current) {
    recent_[next_] = current;
    next_ = (next_ + 1) % kLooks;
    if (looks_ < kLooks) looks_++;
  }
  float mean() const {
    float sum = 0;
    for (const float one : recent_) sum += one;
    return sum / kLooks;
  }

  Card card_;
  uint32_t startedAt_ = 0, freshAt_ = 0, disturbedAt_ = 0, hushedAt_ = 0;
  float current_ = 0, ppm_ = 0, hushedAtLevel_ = 0, recent_[kLooks] = {};
  uint8_t next_ = 0, looks_ = 0, badLooks_ = 0, misses_ = 0, lost_ = 0, silent_ = 0, astray_ = 0, unmatched_ = 0;
  bool settled_ = false, disturbed_ = false, alarm_ = false, hushed_ = false, loud_ = false, worse_ = false;
  bool negativeFault_ = false, noCell_ = false, over_ = false, failing_ = false, present_ = false;
  Lasting good_, negative_;
};

// ---------- Sounds ----------
// Asked every tenth of a second for whether the buzzer should be on.

constexpr uint32_t kTick = 100;

struct Condition {
  bool alarm, hushed, test;
  Fault fault;
  bool batteryLow;
};

inline bool soundNow(const Condition& c, uint32_t tick) {
  if (c.test || (c.alarm && !c.hushed)) {  // four beeps and a pause
    const uint32_t beat = tick % 20;
    return beat < 12 && beat % 3 < 2;
  }
  if (c.alarm) return tick % 100 == 0;  // silenced, but the level is still bad
  const uint32_t inMinute = tick % 600;
  if (c.batteryLow && (inMinute == 0 || inMinute == 3)) return true;
  return c.fault != Fault::kNone && inMinute == 300;
}

}  // namespace gas
