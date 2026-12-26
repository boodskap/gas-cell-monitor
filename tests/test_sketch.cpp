// Runs the sketch itself against a pretend cell with its amplifiers, the converter, the cartridge's
// memory, the button and the radio link: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "gas_cell_monitor.ino"

uint32_t fakeMs = 0;
FakeConverter fakeConverter = {0};
FakeWatchdog fakeWatchdog = {};
FakeScheduler Scheduler;
uint16_t fakeBatteryMv = 4100;
Settings settings, fakeSaved;
bool describeNext = false;
std::map<std::string, std::vector<uint8_t>> fakeFiles;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// ---------- Pins ----------

static bool pressed = false;
static bool latch[8] = {}, output[8] = {};
static bool chipPullsData = false;  // one of the two chips holds the data wire
static bool lineLow(uint8_t pin) { return (output[pin] && !latch[pin]) || (pin == PIN_DATA && chipPullsData) || (pin == PIN_SOUND && pressed); }
static void busMoved();
void digitalWrite(uint8_t pin, uint8_t level) {
  latch[pin] = level != LOW;
  CHECK(!(output[pin] && latch[pin]));  // no pin is ever driven HIGH
  busMoved();
}
void pinMode(uint8_t pin, uint8_t mode) {
  output[pin] = mode == OUTPUT;
  CHECK(!(output[pin] && latch[pin]));
  busMoved();
}
int digitalRead(uint8_t pin) { return lineLow(pin) ? LOW : HIGH; }
int analogRead(uint8_t) { return 0; }

// ---------- The circuit of the wiring diagram ----------

static struct Circuit {
  bool cell = true;       // all three wires of the cell are joined
  bool oxygen = false;    // an oxygen cell joins the reference and the counter side
  double farads = 0.02, cellOhms = 60;  // guesses: the makers do not state them
  double picoamps = 0;    // from the gas, positive when the output rises
  double toGround = 0, toSupply = 0;  // the resistors of the harmless check
  double across = -0.0024;
  double reference = 0.926;
  double feedbackMv = 0;  // A0 - A1
  double sum = 0;         // of feedbackMv, for the converter's mean
  long count = 0;
  void step(double seconds) {
    const double data = lineLow(PIN_DATA) ? 0 : 3.3;
    const double shift = (data - reference) * 0.001;  // 10 k and 10 M
    double amps = picoamps * 1e-12;
    if (cell && !oxygen) {
      const double tau = (33 + cellOhms) * farads, goal = -shift;
      const double before = across;
      across = goal + (across - goal) * exp(-seconds / tau);
      amps += (across - before) * farads / seconds;
    }
    if (!cell) amps = 0;
    if (toGround > 0) amps += reference / toGround;
    if (toSupply > 0) amps -= (3.3 - reference) / toSupply;
    feedbackMv = fmin(fmax(amps * FEEDBACK_OHMS, 0.01 - reference), 3.29 - reference) * 1000;
    sum += feedbackMv;
    count++;
  }
} circuit;

// ---------- The two chips, wire by wire ----------

struct Chip {
  uint8_t address;
  bool present = true;
  enum { kIdle, kAddress, kWrite, kRead } state = kIdle;
  int bit = 0;
  uint8_t shift = 0;
  bool pulls = false, acking = false, first = true, lastAck = false;
  explicit Chip(uint8_t a) : address(a) {}
  virtual ~Chip() {}
  virtual void took(uint8_t byte, bool firstByte) = 0;
  virtual uint8_t gives() = 0;
  virtual void stopped() {}
  void startSeen() { state = kAddress; bit = 0; shift = 0; pulls = acking = false; first = true; }
  void stopSeen() { if (state != kIdle) stopped(); state = kIdle; pulls = acking = false; }
  void clockUp(bool data) {
    if (state == kIdle) return;
    if (acking) { lastAck = !data; return; }
    if (state != kRead) shift = static_cast<uint8_t>(shift << 1 | data);
    bit++;
  }
  void clockDown() {
    if (state == kIdle) return;
    if (acking) {  // the ninth clock is over
      acking = pulls = false;
      bit = 0;
      if (state == kAddress) { state = shift & 1 ? kRead : kWrite; if (state == kRead) shift = gives(); else shift = 0; }
      else if (state == kRead) { if (!lastAck) { state = kIdle; return; } shift = gives(); }
      else shift = 0;
      if (state == kRead) pulls = !(shift & 0x80);
      return;
    }
    if (bit < 8) {
      if (state == kRead) pulls = !(shift >> (7 - bit) & 1);
      return;
    }
    acking = true;
    if (state == kAddress) {
      if (!present || shift >> 1 != address) { state = kIdle; acking = pulls = false; return; }
      pulls = true;
    } else if (state == kWrite) {
      took(shift, first);
      first = false;
      pulls = true;
    } else {
      pulls = false;
    }
  }
};

struct Ads : Chip {
  Ads() : Chip(0x48) {}
  uint8_t where = 0, got = 0, given = 0;
  uint16_t config = 0x8583, result = 0, half = 0;
  uint32_t startedAt = 0;
  bool running = false;
  void took(uint8_t byte, bool firstByte) override {
    if (firstByte) { where = byte; got = 0; given = 0; return; }
    half = static_cast<uint16_t>(half << 8 | byte);
    if (++got == 2 && where == 1) { config = half & 0x7FFF; running = true; startedAt = fakeMs; circuit.sum = 0; circuit.count = 0; }
  }
  void finish() {
    if (!running || fakeMs - startedAt < 139) return;
    running = false;
    config |= 0x8000;
    const int input = config >> 12 & 7, gain = config >> 9 & 7;
    double mv = input == 0 ? (circuit.count ? circuit.sum / circuit.count : 0) : input == 7 ? circuit.reference * 1000 : circuit.cell ? 700 : 3290;
    if (circuit.oxygen && input == 6) mv = circuit.reference * 1000;
    result = static_cast<uint16_t>(static_cast<int16_t>(fmin(fmax(lround(mv / Converter::fullScaleMv(gain) * 32768), -32768.0), 32767.0)));
  }
  uint8_t gives() override {
    finish();
    const uint16_t value = where == 1 ? config : result;
    return static_cast<uint8_t>(given++ % 2 ? value : value >> 8);
  }
} ads;

struct Cartridge : Chip {
  Cartridge() : Chip(0x50) { wipe(); }
  uint8_t bytes[256];
  uint8_t at = 0;
  std::vector<uint8_t> page;
  uint32_t busyUntil = 0;
  void wipe() { memset(bytes, 0xFF, sizeof(bytes)); }
  void took(uint8_t byte, bool firstByte) override { if (firstByte) { at = byte; page.clear(); } else page.push_back(byte); }
  uint8_t gives() override { return bytes[at++]; }
  void stopped() override {
    CHECK(page.size() <= 8);
    for (const uint8_t b : page) { bytes[at] = b; at = static_cast<uint8_t>((at & 0xF8) | ((at + 1) & 7)); }
    page.clear();
  }
  void preset(uint8_t type, int32_t span, int32_t zero) { gas::Card c; c.type = type; c.span = span; c.zero = zero; gas::packCard(c, bytes); }
} cartridge;

static void busMoved() {
  static bool clockWas = true, dataWas = true;
  const bool clock = !lineLow(PIN_CLOCK), data = !lineLow(PIN_DATA);
  if (clock && clockWas && dataWas && !data) { ads.startSeen(); cartridge.startSeen(); }
  else if (clock && clockWas && !dataWas && data) { ads.stopSeen(); cartridge.stopSeen(); }
  else if (clock && !clockWas) { ads.clockUp(data); cartridge.clockUp(data); }
  else if (!clock && clockWas) {
    ads.clockDown(); cartridge.clockDown();
    chipPullsData = ads.pulls || cartridge.pulls;
  }
  clockWas = clock;
  dataWas = !lineLow(PIN_DATA);
}

// ---------- Running it ----------

struct Told { double level; int code, alarm, fault; };
static std::vector<Told> heard;
static bool listening = true;
static uint32_t roundAt = 0;
static long sounded = 0, ticks = 0, starts = 0, longest = 0;

static void round() {
  sensorlink::Report r;
  measure(r, 25);
  Told t = {-1, 0, r.values.get(sensorlink::kAlarm, 9), r.values.get(sensorlink::kSensorFault, 9)};
  for (const uint8_t code : {sensorlink::kAmmonia, sensorlink::kHydrogenSulfide, sensorlink::kChlorine, sensorlink::kAirOxygen}) {
    const sensorlink::Item* item = r.values.find(code);
    if (item) t.code = code, t.level = item->value / (code == sensorlink::kChlorine ? 100.0 : 10.0);
  }
  if (listening) heard.push_back(t);
  reported(listening);
  roundAt = millis();
}
static void run(uint32_t ms) {
  const uint32_t start = millis();
  long now = 0;
  while (millis() - start < ms) {
    const uint32_t tickAt = millis();
    const bool before = lineLow(PIN_SOUND);
    alarmTick();
    const bool buzzing = lineLow(PIN_SOUND);
    ticks++;
    sounded += buzzing;
    starts += buzzing && !before;
    now = buzzing ? now + 1 : 0;
    if (now > longest) longest = now;
    if (ticks % 10 == 0 && ((reportNow() && millis() - roundAt >= 5000) || millis() - roundAt >= 900000)) round();
    for (int i = 0; i < 20; i++) circuit.step(gas::kTick / 20000.0);
    fakeMs = tickAt + gas::kTick;
  }
}
static void forget() { heard.clear(); sounded = ticks = starts = longest = 0; }
static void press(uint32_t ms) { pressed = true; run(ms); pressed = false; run(200); }
static const uint32_t kMin = gas::kMinute;

// As after a restart: only the two files and the cartridge last
static void restart() {
  watch = gas::Watch();
  news = told = measured = News();
  order = Order();
  everTold = testAsked = tellTest = cardRead = false;
  soundTestUntil = nextTest = calibrateUntil = 0;
  calibratePpm = 0;
  beepPlan = 0;
  gain = 5;
  settings.product = sensorlink::Items<sensorlink::kMaxSettings>();
  for (const sensorlink::Item& item : PRODUCT_SETTINGS) settings.product.add(item.code, item.value);
  if (fakeSaved.product.count) settings = fakeSaved;
  setup();
  forget();
}
static void factory() { fakeFiles.clear(); fakeSaved = Settings(); }
static void set(uint8_t code, int32_t value) { settings.product.change(code, value); fakeSaved = settings; }
static const double kSpan[5] = {0, 135000, 700000, 600000, 478};
static void level(int type, double ppm, double span = 0) {
  circuit.picoamps = ppm * (span > 0 ? span : kSpan[type]) * (type == 3 || type == 4 ? -1 : 1);
}
// A cartridge that is set up, fresh in a monitor that has settled
static void fitted(int type, double ppm = 0) {
  factory();
  cartridge.preset(type, static_cast<int32_t>(kSpan[type]), 0);
  cartridge.present = circuit.cell = true;
  circuit.oxygen = type == 4;
  circuit.across = -0.0024;
  level(type, type == 4 && ppm == 0 ? 209000 : ppm);
  restart();
  run(7 * kMin);
}

int main() {
  // ---------- The rules alone ----------
  {
    gas::Card c; c.type = 3; c.span = 612345; c.zero = -4321;
    uint8_t b[16];
    gas::packCard(c, b);
    const gas::Card d = gas::unpackCard(b);
    CHECK(d.type == 3 && d.span == 612345 && d.zero == -4321);
    for (int i = 0; i < 128; i++) { b[i / 8] ^= 1 << i % 8; CHECK(!gas::unpackCard(b).usable()); b[i / 8] ^= 1 << i % 8; }
    const uint8_t text[] = "123456789";
    CHECK(gas::checkOf(text, 9) == 0xCBF43926u);
  }

  // ---------- Each gas: clean air, alarm, end of the alarm ----------
  const double least[5] = {0, 24, 9.5, 0.48, 0}, most[5] = {0, 25.5, 10.2, 0.51, 0};
  for (int type = 1; type <= 3; type++) {
    fitted(type);
    CHECK(setting(sensorlink::kGasType) == type && setting(sensorlink::kCellPaPerPpm) == lround(kSpan[type]));
    CHECK(setting(sensorlink::kHighGasPpb) == lround(gas::kindOf(type).limit * 1000));
    CHECK(starts <= 1 && heard.back().level == 0 && heard.back().fault == 0 && heard.back().alarm == 0);
    forget(); run(24 * 60 * kMin);  // a day of clean air, with its test pulses
    CHECK(starts == 0 && heard.size() >= 90 && heard.size() <= 100);
    for (const Told& t : heard) CHECK(t.level == 0 && t.fault == 0 && t.alarm == 0);
    level(type, least[type]); run(30 * kMin);
    CHECK(!watch.alarm() && starts == 0 && fabs(heard.back().level - least[type]) < 0.11);
    level(type, most[type]); forget(); run(15000);
    CHECK(watch.alarm() && starts > 0 && heard.back().alarm == 1);
    // The alarm is told every two minutes, and sounds also when nobody listens
    forget(); run(10 * kMin);
    CHECK(sounded > 0.35 * ticks && heard.size() >= 5 && heard.size() <= 7);
    listening = false; forget(); run(kMin); CHECK(sounded > 200); listening = true;
    // Silenced for five minutes, with a chirp every ten seconds
    press(300); forget(); run(4 * kMin);
    CHECK(starts >= 23 && starts <= 25 && watch.alarm() && heard.back().alarm == 1);
    run(80000); forget(); run(10000); CHECK(sounded > 35);
    // Twice the level can't be silenced
    press(300); level(type, 2.1 * gas::kindOf(type).limit); run(12000); forget(); run(10000); CHECK(sounded > 35);
    press(300); run(5000); forget(); run(10000); CHECK(sounded > 35);
    // Far beyond the range: alarm, and never more than the range is told
    level(type, 40 * gas::kindOf(type).range); run(30000); CHECK(watch.alarm()); round();
    CHECK(heard.back().level == gas::kindOf(type).range && heard.back().fault == 0);
    level(type, 0); run(2 * kMin); CHECK(!watch.alarm()); forget(); run(kMin); CHECK(starts == 0);
    // The setting: can be made stricter, but not switched off
    set(sensorlink::kHighGasPpb, 1000000); level(type, gas::kindOf(type).mostLimit * 1.02); run(15000); CHECK(watch.alarm());
    level(type, 0); run(3 * kMin);
    set(sensorlink::kHighGasPpb, 10); level(type, gas::kindOf(type).leastLimit * 1.05); run(15000); CHECK(watch.alarm());
    level(type, gas::kindOf(type).leastLimit * 0.7); run(3 * kMin); CHECK(!watch.alarm());
  }

  // ---------- Oxygen ----------
  fitted(4);
  CHECK(setting(sensorlink::kGasType) == 4 && fabs(heard.back().level - 20.9) < 0.06 && heard.back().code == sensorlink::kAirOxygen);
  forget(); run(24 * 60 * kMin); CHECK(starts == 0);
  for (const Told& t : heard) CHECK(t.fault == 0 && t.alarm == 0 && fabs(t.level - 20.9) < 0.06);
  level(4, 196000); run(kMin); CHECK(!watch.alarm());
  level(4, 194000); run(15000); CHECK(watch.alarm());
  press(300); run(kMin); CHECK(watch.hushed());
  level(4, 178000); run(10000); CHECK(!watch.hushed());
  press(300); run(1000); CHECK(!watch.hushed());
  level(4, 209000); run(2 * kMin); CHECK(!watch.alarm());
  level(4, 237000); run(15000); CHECK(watch.alarm());
  level(4, 209000); run(2 * kMin); CHECK(!watch.alarm());
  // No current at all: no oxygen, or a dead cell. Both the alarm and the fault, and no figure
  level(4, 0); run(kMin); CHECK(watch.alarm() && watch.fault() == gas::Fault::kNoCell && heard.back().level == -1 && heard.back().fault == 1);
  // The settings can't weaken it beyond 18 and 25 %
  level(4, 209000); run(2 * kMin);
  set(sensorlink::kLowAirOxygen, 100); set(sensorlink::kHighAirOxygen, 300);
  level(4, 179000); run(15000); CHECK(watch.alarm());
  level(4, 209000); run(2 * kMin); level(4, 251000); run(15000); CHECK(watch.alarm());

  // ---------- Which numbers win ----------
  // A blank cartridge: a fault with a chirp each minute and no figure, until both numbers are set
  factory(); cartridge.wipe(); circuit.oxygen = false; circuit.across = -0.0024; level(2, 0); restart(); run(8 * kMin);
  CHECK(watch.fault() == gas::Fault::kNotSetUp && heard.back().fault == 1 && heard.back().level == -1);
  forget(); run(10 * kMin); CHECK(starts == 10);
  set(sensorlink::kGasType, 3); run(kMin); CHECK(watch.fault() == gas::Fault::kNotSetUp && !watch.card().usable());
  set(sensorlink::kCellPaPerPpm, 5000); run(kMin); CHECK(watch.fault() == gas::Fault::kNotSetUp);  // not believable
  set(sensorlink::kCellPaPerPpm, 550000); run(8 * kMin);
  CHECK(watch.fault() == gas::Fault::kNone && watch.card().type == 3 && watch.card().span == 550000 && setting(sensorlink::kHighGasPpb) == 500 && heard.back().level == 0);
  // The same over USB, which restarts the sensor afterwards
  set(sensorlink::kCellPaPerPpm, 560000); restart(); run(8 * kMin);
  CHECK(watch.card().span == 560000 && watch.fault() == gas::Fault::kNone);
  // Another gas alone: the old span is not used for it, and the cartridge keeps what it has
  set(sensorlink::kGasType, 2); run(kMin);
  CHECK(setting(sensorlink::kCellPaPerPpm) == 1 && watch.card().type == 3 && watch.fault() == gas::Fault::kNotSetUp);
  set(sensorlink::kCellPaPerPpm, 710000); run(8 * kMin); CHECK(watch.card().type == 2 && watch.fault() == gas::Fault::kNone);
  // Another cartridge brings its own numbers: while running, and while the power was off
  cartridge.present = circuit.cell = false; run(kMin); CHECK(watch.fault() == gas::Fault::kNoCartridge && heard.back().level == -1 && heard.back().fault == 1);
  cartridge.preset(1, 120000, 500); cartridge.present = circuit.cell = true; circuit.across = -0.0024; run(kMin);
  CHECK(setting(sensorlink::kGasType) == 1 && setting(sensorlink::kCellPaPerPpm) == 120000 && setting(sensorlink::kHighGasPpb) == 25000 && !watch.settled());
  run(7 * kMin); CHECK(watch.fault() == gas::Fault::kNone && watch.settled());
  cartridge.preset(3, 480000, 0); restart(); run(kMin);
  CHECK(setting(sensorlink::kGasType) == 3 && setting(sensorlink::kCellPaPerPpm) == 480000 && watch.card().span == 480000 && setting(sensorlink::kHighGasPpb) == 500);
  // Swapped with the power off, and a setting changed too: the cartridge wins
  cartridge.preset(2, 820000, 0); set(sensorlink::kCellPaPerPpm, 490000); restart(); run(kMin);
  CHECK(watch.card().span == 820000 && setting(sensorlink::kCellPaPerPpm) == 820000);
  // An alarm level of somebody's own stays for the same gas
  set(sensorlink::kHighGasPpb, 5000); cartridge.preset(2, 900000, 0); restart(); run(kMin); CHECK(setting(sensorlink::kHighGasPpb) == 5000);

  // ---------- Clean air and calibration ----------
  fitted(1); level(1, 2.5); run(3 * kMin); CHECK(fabs(watch.shown() - 2.5) < 0.1);
  forget(); press(10000); run(5000); CHECK(longest >= 100 && starts == 1 && fabs(watch.shown()) < 0.1);
  restart(); run(8 * kMin); CHECK(watch.shown() == 0 && watch.card().zero > 300000);  // it stands in the cartridge
  level(1, 9); run(3 * kMin); forget(); press(10000); run(5000); CHECK(starts == 3 && watch.shown() > 6);  // refused
  fitted(3); level(3, 0.35); run(3 * kMin); press(10000); run(5000); CHECK(watch.card().zero == 0);
  // Known gas: 25 ppm of hydrogen sulfide on a cell that has lost a fifth. Waits for the plateau
  fitted(2); set(sensorlink::kCalibrate, 2500); run(3 * kMin); CHECK(watch.card().span == 700000);
  for (int i = 1; i <= 20; i++) { level(2, 25 * (1 - exp(-i / 4.0)), 560000); run(10000); }
  run(3 * kMin); CHECK(fabs(watch.card().span - 560000) < 9000 && setting(sensorlink::kCellPaPerPpm) == watch.card().span && watch.alarm());
  const int32_t after = watch.card().span;
  level(2, 0); run(3 * kMin); level(2, 12, 560000); run(30 * kMin); CHECK(watch.card().span == after);  // acts once
  level(2, 0); restart(); run(8 * kMin); CHECK(watch.card().span == after);
  // Nothing comes: given up after 20 minutes with three beeps
  set(sensorlink::kCalibrate, 0); run(5000); set(sensorlink::kCalibrate, 2600); forget(); run(25 * kMin); CHECK(starts == 3 && watch.card().span == after);
  // Oxygen in fresh air, by the button and by the setting
  fitted(4); level(4, 200000); run(3 * kMin); press(10000); run(kMin); CHECK(fabs(watch.percent() - 20.9) < 0.05);
  fitted(4); level(4, 196000); run(3 * kMin); set(sensorlink::kCalibrate, 2090); run(kMin); CHECK(fabs(watch.percent() - 20.9) < 0.05);
  // A cell far off is not taken for fresh air by the button
  fitted(4); set(sensorlink::kLowAirOxygen, 180); level(4, 185000); run(3 * kMin); press(10000); run(kMin); CHECK(fabs(watch.percent() - 18.5) < 0.05);

  // ---------- Faults ----------
  // A wire of the cell comes off: found within two minutes by the counter electrode's voltage
  fitted(2); circuit.cell = false; run(3 * kMin); CHECK(watch.fault() == gas::Fault::kNoCell && heard.back().fault == 1);
  circuit.cell = true; run(3 * kMin); CHECK(watch.fault() == gas::Fault::kNone);
  // The test pulse finds cells of very different kinds and leaves no false figure behind
  for (int type = 1; type <= 3; type++) for (const double farads : {0.001, 0.01, 0.1, 0.5}) for (const double ohms : {5.0, 60.0, 400.0}) {
    circuit.farads = farads; circuit.cellOhms = ohms;
    fitted(type); forget(); run(30 * kMin); press(300); run(10 * kMin);
    if (watch.fault() != gas::Fault::kNone || watch.missedOne() || watch.alarm() || watch.shown() != 0) std::printf("FAILED: gas %d, cell of %g F, %g ohms: fault %d, %g ppm\n", type, farads, ohms, int(watch.fault()), watch.ppm()), failures++;
  }
  circuit.farads = 0.02; circuit.cellOhms = 60;
  // No pulse comes through: a cell that does not answer
  fitted(2); circuit.farads = 1e-9; run(7 * 60 * kMin); CHECK(watch.fault() == gas::Fault::kNoCell); circuit.farads = 0.02;
  // A current the wrong way
  fitted(2); level(2, -8); run(4 * kMin); CHECK(watch.fault() == gas::Fault::kNegative && heard.back().level == -1);
  // The converter stops, and comes back
  fitted(2); ads.present = false; run(kMin); CHECK(watch.fault() == gas::Fault::kElectronics && heard.back().fault == 1);
  ads.present = true; run(2 * kMin); CHECK(watch.fault() == gas::Fault::kNone);
  // The reference is wrong
  circuit.reference = 0.5; run(3 * kMin); CHECK(watch.fault() == gas::Fault::kElectronics && heard.back().fault == 1); circuit.reference = 0.926; run(3 * kMin);
  CHECK(watch.fault() == gas::Fault::kNone);
  // The cartridge is pulled out during an alarm: the alarm goes on until somebody presses the button
  fitted(2); level(2, 40); run(30000); CHECK(watch.alarm()); cartridge.present = circuit.cell = false; run(5 * kMin); CHECK(watch.alarm());
  press(300); run(5000); CHECK(!watch.alarm() && watch.fault() == gas::Fault::kNoCartridge);
  cartridge.present = circuit.cell = true;

  // ---------- Button, battery, clock ----------
  fitted(2); run(kMin); forget(); press(300); run(9000);
  CHECK(sounded >= 17 && sounded <= 23 && heard.size() == 1 && heard[0].alarm == 0);
  run(3 * kMin); pressed = true; level(2, 15); run(5 * kMin); CHECK(watch.alarm()); pressed = false; level(2, 0); run(4 * kMin); CHECK(!watch.alarm());
  forget(); fakeBatteryMv = 3500; run(kMin); forget(); run(10 * kMin); CHECK(starts == 20);
  fakeBatteryMv = 3200; level(2, 30); run(kMin); forget(); run(kMin); CHECK(sounded > 200);
  level(2, 0); fakeBatteryMv = 4100; run(6 * kMin);
  fakeMs = 0xFFFFFFFFu - 20000; roundAt = fakeMs; restart(); run(7 * kMin); level(2, 30); run(kMin); CHECK(watch.alarm());

  // ---------- The harmless check in the README ----------
  // 1000 uF stands for the cell, and a resistor for the gas
  circuit.farads = 0.001; circuit.cellOhms = 0;
  const char* names[5] = {"", "ammonia", "hydrogen sulfide", "chlorine", "oxygen"};
  for (int type = 1; type <= 4; type++) {
    fitted(type); level(type, 0); CHECK(type == 4 || watch.fault() == gas::Fault::kNone);
    (type == 3 ? circuit.toSupply : type == 4 ? circuit.toSupply : circuit.toGround) = type == 4 ? 24000 : type == 3 ? 1e6 : 100000;
    run(kMin);
    std::printf("Check, %s: %.2f%s\n", names[type], watch.shown(), type == 4 ? " %" : " ppm");
    CHECK(watch.alarm() == (type != 4) && watch.fault() == gas::Fault::kNone);
    circuit.toGround = circuit.toSupply = 0;
  }

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
