// Gas monitor with cells that can be swapped: Seeed XIAO nRF52840 + Wio-SX1262 + a potentiostat for one
// electrochemical cell (ammonia, hydrogen sulfide, chlorine or oxygen), a buzzer and a button. The cell
// sits in a cartridge with a small memory that knows which gas it is for and how strong its current is.
//
// UNCERTIFIED PROOF OF CONCEPT. It must not replace a certified gas detector, and nobody may enter a
// tank, a pit or a sewer because of what it says.
//
// The cell, the buzzer and the button have a task of their own. So the alarm sounds without the
// receiver, and also while the radio is busy or somebody changes settings over USB. Radio, LoRaWAN
// and settings are in sensor_node.h, which every sensor product shares.
#include "converter.h"
#include "gas_watch.h"
#include "two_wire.h"
#include "sensor_node.h"

// One pin for both: LOW sounds the buzzer, whoever pulls it, the program or the button. The program
// never drives it HIGH, because a press would then be a short circuit.
constexpr uint8_t PIN_SOUND = D0;
constexpr uint8_t PIN_CLOCK = D6;
constexpr uint8_t PIN_DATA = D7;  // also leads to the cell's reference side, through 10 MOhm

// A tick is a tenth of a second
constexpr uint32_t LOOK_TICKS = 50;         // look at the cell every 5 s
constexpr uint32_t MINUTE_TICKS = 600;
constexpr uint32_t TEST_TICKS = 6 * 36000;  // test the cell every six hours
constexpr uint32_t CLEAN_AIR_TICKS = 80;    // hold the button this long to say that the air is clean
constexpr uint32_t STUCK_TICKS = 300;       // held longer than this, it counts as stuck
constexpr uint32_t CALIBRATE_TICKS = 20 * MINUTE_TICKS;  // wait this long for the known gas to be steady

// What the alarm task has found, for the reports and the settings
struct News {
  bool settled, hasLevel, alarm, cardRead;
  gas::Fault fault;
  float level;
  gas::Card card;
};
News news = {};
// What the main task wants from it
struct Order {
  bool write, calibrate;
  gas::Card card;
  float ppm;
};
Order order = {};
volatile bool testAsked = false;  // by the button

News latest() {
  taskENTER_CRITICAL();
  const News copy = news;
  taskEXIT_CRITICAL();
  return copy;
}

// ---------- The alarm's own task ----------

gas::Watch watch;
TwoWire2 wires(PIN_CLOCK, PIN_DATA);
Converter converter(wires);
Memory memory(wires);

bool cardRead = false;         // a cartridge is in, and its memory was read
uint8_t gain = 5;
uint32_t soundTestUntil = 0;
uint32_t nextTest = 0;         // tick
uint32_t calibrateUntil = 0;   // tick
float calibratePpm = 0;        // 0: nothing to do
uint8_t beepPlan = 0;          // 1: one long beep for yes, 3: three short ones for no
uint8_t beepAt = 0;

void say(bool yes) {
  beepPlan = yes ? 1 : 3;
  beepAt = 0;
}

void publish() {
  const News found = {watch.settled(), watch.hasLevel(), watch.alarm(), cardRead, watch.fault(), watch.shown(), watch.card()};
  taskENTER_CRITICAL();
  news = found;
  taskEXIT_CRITICAL();
}

// Writes the cartridge's memory, and believes only what it reads back.
bool store(const gas::Card& card, uint32_t now) {
  uint8_t bytes[gas::kCardBytes], back[gas::kCardBytes];
  gas::packCard(card, bytes);
  if (!memory.write(bytes, sizeof(bytes)) || !memory.read(back, sizeof(back)) || memcmp(bytes, back, sizeof(back)) != 0) return false;
  watch.use(card, false, now);
  return true;
}

void lookAtCartridge(uint32_t tick, uint32_t now) {
  const bool present = memory.present();
  if (!present) cardRead = false;
  if (present && (!cardRead || tick % MINUTE_TICKS == 0)) {
    uint8_t bytes[gas::kCardBytes];
    if (memory.read(bytes, sizeof(bytes))) {
      const gas::Card card = gas::unpackCard(bytes);
      const bool another = !cardRead || !card.sameCell(watch.card());
      if (another) nextTest = tick;  // as soon as it has settled
      // A cartridge that comes back starts anew, because it may be another one
      watch.use(card, another, now);
      cardRead = true;
    }
  }
  const bool matches = watch.card().usable() && setting(sensorlink::kGasType) == watch.card().type && setting(sensorlink::kCellPaPerPpm) == watch.card().span;
  watch.cartridge(cardRead, matches || !cardRead);
}

gas::Limits limits() {
  gas::Limits l;
  l.gasPpm = setting(sensorlink::kHighGasPpb) / 1000.0f;
  l.lowOxygen = setting(sensorlink::kLowAirOxygen) / 10.0f;
  l.highOxygen = setting(sensorlink::kHighAirOxygen) / 10.0f;
  return l;
}

float toPicoamps(float mv) { return mv * 1e9f / FEEDBACK_OHMS; }

float lastPicoamps = 0;

// Step by step through one look, so that nothing waits. `step` counts the ticks since the look began.
void lookAtCell(uint32_t step, uint32_t tick, uint32_t now) {
  static bool asked = false;
  if (step == 0) {
    lookAtCartridge(tick, now);
    asked = converter.ask(Converter::kCell, gain);
    return;
  }
  if (step != 2 && step != 4 && step != 6) return;
  if (step > 2 && !asked) return;
  float mv = 0;
  bool atEnd = false;
  const bool good = asked && converter.answer(mv, atEnd);
  asked = false;
  if (good && atEnd && gain > 3) {  // too fine for this much: once more, coarser
    gain--;
    asked = converter.ask(Converter::kCell, gain);
    return;
  }
  watch.converter(good);
  if (good && cardRead) {
    lastPicoamps = toPicoamps(mv);
    // The output can't fall further than from the reference to GND
    watch.look(lastPicoamps, atEnd || mv < -850, limits(), now);
    if (gain < 5 && fabsf(mv) < 0.4f * Converter::fullScaleMv(gain)) gain++;
  }
  publish();
}

// Once a minute: is the reference where it should be, and does the counter electrode hold the cell?
void lookAtVoltages(uint32_t inMinute) {
  static bool asked = false;
  float mv = 0;
  bool atEnd = false;
  if (inMinute == 10) asked = converter.ask(Converter::kReference, 2);
  if (inMinute == 12) watch.reference(asked && converter.answer(mv, atEnd) && mv >= REFERENCE_LOW_MV && mv <= REFERENCE_HIGH_MV);
  if (inMinute == 14) asked = cardRead && converter.ask(Converter::kCounter, 1);
  if (inMinute == 16 && asked && converter.answer(mv, atEnd)) watch.steered(mv >= COUNTER_LOW_MV && mv <= COUNTER_HIGH_MV);
}

// A pulse of 3 mV on the cell. A cell that is there answers with a current. An oxygen cell needs no
// test, because it always gives a current.
void testCell(uint32_t tick, uint32_t now) {
  static bool running = false, asked = false;
  const uint32_t inMinute = tick % MINUTE_TICKS;
  if (inMinute == 32 && running) {
    running = false;
    wires.letGoData();
    float mv = 0;
    bool atEnd = false;
    const bool good = asked && converter.answer(mv, atEnd);
    const bool answered = good && (atEnd || toPicoamps(mv) - lastPicoamps >= PULSE_ANSWER_PA);
    watch.disturbed(now);
    if (good) watch.tested(answered);
    nextTest = tick + (answered ? TEST_TICKS : MINUTE_TICKS / 2);
    return;
  }
  if (inMinute != 30 || !cardRead || !watch.settled() || !watch.card().usable() || watch.card().type == gas::kOxygen) return;
  if (watch.alarm() || static_cast<int32_t>(tick - nextTest) < 0) return;
  asked = converter.ask(Converter::kCell, 3);
  wires.holdData();
  watch.disturbed(now);
  running = true;
}

// The orders from the settings
void obeyOrders(uint32_t tick, uint32_t now) {
  if (tick % LOOK_TICKS != 40) return;
  taskENTER_CRITICAL();
  const Order todo = order;
  order.write = order.calibrate = false;
  taskEXIT_CRITICAL();
  if (todo.write && cardRead) say(store(todo.card, now));
  if (todo.calibrate) {
    calibratePpm = todo.ppm;
    calibrateUntil = tick + CALIBRATE_TICKS;
  }
  if (calibratePpm > 0) {
    gas::Card card;
    if (cardRead && watch.calibrate(calibratePpm, card)) {
      say(store(card, now));
      calibratePpm = 0;
    } else if (static_cast<int32_t>(tick - calibrateUntil) >= 0) {
      say(false);
      calibratePpm = 0;
    }
  }
  publish();
}

void lookAtButton(bool pressed, uint32_t tick, uint32_t now) {
  static uint32_t held = 0;  // ticks
  if (pressed) {
    held++;
    return;
  }
  if (held > 0 && held < STUCK_TICKS) {
    if (watch.alarm()) {
      watch.hush(now);
    } else if (held >= CLEAN_AIR_TICKS) {
      gas::Card card;
      say(cardRead && watch.cleanAir(card) && store(card, now));
    } else {
      soundTestUntil = tick + 41;
      testAsked = true;  // also sends a report, which tests the radio
      nextTest = tick;   // and tests the cell within a minute
    }
    publish();
  }
  held = 0;
}

// One long beep for yes, three short ones for no. A pause comes first, because the button itself
// sounds the buzzer while it is held.
bool answerBeep() {
  if (beepPlan == 0) return false;
  const uint8_t at = beepAt++;
  const bool sound = beepPlan == 1 ? at >= 5 && at < 15 : at >= 5 && at < 14 && (at - 5) % 3 == 0;
  if (at >= 15) beepPlan = 0;
  return sound;
}

// Runs every tenth of a second.
void alarmTick() {
  static uint32_t tick = 0;
  static bool batteryLow = false, sounding = false, pressed = false;
  const uint32_t now = millis();
  // While the program sounds the buzzer it can't see the button, so it looks in the pauses
  if (!sounding) pressed = digitalRead(PIN_SOUND) == LOW;
  lookAtCell(tick % LOOK_TICKS, tick, now);
  lookAtVoltages(tick % MINUTE_TICKS);
  testCell(tick, now);
  obeyOrders(tick, now);
  lookAtButton(pressed, tick, now);
  if (tick % MINUTE_TICKS == 25) batteryLow = withConverter(readBatteryMv) < BATTERY_SAVE_MV;
  const gas::Condition condition = {watch.alarm(), watch.hushed(), static_cast<int32_t>(soundTestUntil - tick) > 0, watch.fault(), batteryLow};
  const bool answer = answerBeep();
  sounding = gas::soundNow(condition, tick) || (answer && !watch.alarm());
  if (sounding) {
    digitalWrite(PIN_SOUND, LOW);
    pinMode(PIN_SOUND, OUTPUT);
  } else {
    pinMode(PIN_SOUND, INPUT_PULLUP);
  }
  tick++;
}

// If this task ever stops, the chip starts again after two minutes. Uploading a new program has to
// fit into that time too, because the watchdog goes on through a restart by software.
void startWatchdog() {
  NRF_WDT->CONFIG = WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos;
  NRF_WDT->CRV = 120 * 32768 - 1;
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
}

void alarmTask() {
  alarmTick();
  NRF_WDT->RR[0] = WDT_RR_RR_Reload;
  delay(gas::kTick);
}

// ---------- Settings and cartridge ----------

struct Kept {  // in the chip's flash
  gas::Pairing pairing;
  int32_t calibrate;
};
constexpr const char* KEPT_FILE = "/cartridge";
Kept kept = {};

// Runs in the main task: brings the settings and the cartridge together. See pairUp().
void pairSettings(const News& now) {
  bool save = false;
  if (now.cardRead) {
    const int32_t typeBefore = kept.pairing.type;
    gas::Choice choice = {setting(sensorlink::kGasType), setting(sensorlink::kCellPaPerPpm)};
    bool write = false;
    if (gas::pairUp(kept.pairing, choice, now.card, write)) {
      save = true;
      settings.product.change(sensorlink::kGasType, choice.type);
      settings.product.change(sensorlink::kCellPaPerPpm, choice.span);
      // Each gas has its own first alarm level
      if (choice.type != typeBefore && choice.type != gas::kOxygen) settings.product.change(sensorlink::kHighGasPpb, lroundf(gas::kindOf(choice.type).limit * 1000));
      saveSettings(settings);
      describeNext = true;
    }
    if (write) {
      gas::Card card;  // the numbers of a new cell, so its zero starts at 0
      card.type = static_cast<uint8_t>(choice.type);
      card.span = choice.span;
      taskENTER_CRITICAL();
      order.card = card;
      order.write = true;
      taskEXIT_CRITICAL();
    }
  }
  const int32_t calibrate = setting(sensorlink::kCalibrate);
  if (calibrate != kept.calibrate) {
    kept.calibrate = calibrate;
    save = true;
    if (calibrate != 0) {
      const float amount = calibrate / 100.0f;
      taskENTER_CRITICAL();
      order.ppm = setting(sensorlink::kGasType) == gas::kOxygen ? amount * gas::kPpmPerPercent : amount;
      order.calibrate = true;
      taskEXIT_CRITICAL();
    }
  }
  if (save) writeFile(KEPT_FILE, &kept, sizeof(kept));
}

// ---------- What sensor_node.h asks for ----------

News measured = {}, told = {};
bool everTold = false, tellTest = false;
uint32_t toldAt = 0;

void prepareSensor() {
  pinMode(PIN_SOUND, INPUT_PULLUP);
  wires.begin();
}

// Asked every second while the sensor sleeps.
bool reportNow() {
  const News now = latest();
  pairSettings(now);
  if (testAsked) {
    testAsked = false;
    tellTest = true;
  }
  if (tellTest || !everTold) return true;
  if (now.alarm != told.alarm || now.settled != told.settled || !now.card.sameCell(told.card)) return true;
  if ((now.fault == gas::Fault::kNone) != (told.fault == gas::Fault::kNone)) return true;
  return now.alarm && millis() - toldAt >= ALARM_REPEAT_MS;
}

void measure(sensorlink::Report& report, float) {
  measured = latest();
  if (measured.hasLevel) {
    const float level = measured.level;
    switch (measured.card.type) {
      case gas::kAmmonia: report.values.add(sensorlink::kAmmonia, lroundf(level * 10)); break;
      case gas::kHydrogenSulfide: report.values.add(sensorlink::kHydrogenSulfide, lroundf(level * 10)); break;
      case gas::kChlorine: report.values.add(sensorlink::kChlorine, lroundf(level * 100)); break;
      case gas::kOxygen: report.values.add(sensorlink::kAirOxygen, lroundf(level * 10)); break;
    }
  }
  report.values.add(sensorlink::kAlarm, measured.alarm);
  report.values.add(sensorlink::kSensorFault, measured.fault != gas::Fault::kNone);
}

void reported(bool delivered) {
  tellTest = false;
  if (!delivered) return;
  told = measured;
  toldAt = millis();
  everTold = true;
}

void setup() {
  beginNode();
  if (!readFile(KEPT_FILE, &kept, sizeof(kept))) kept = Kept();
  watch.begin(millis());
  say(true);  // one beep: the buzzer works
  startWatchdog();
  Scheduler.startLoop(alarmTask, 1024, TASK_PRIO_NORMAL, "alarm");
}

void loop() { runNode(); }
