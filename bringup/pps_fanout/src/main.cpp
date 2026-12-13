// Bring-up spike: does one PPS pin, captured on TIM4, latch TIM2 and TIM5?
//
// Option B (the plan):
//   PPS     PB6  TIM4_CH1 (CN7)   TIM4 TRGO = compare pulse (MMS=011) on each capture
//   Input A PA5  TIM2_ETR (CN9)   external clock mode 2, CH1 captures on TRC (ITR3)
//   Input B PA4  TIM5_ETR (CN9)   external clock mode 2, CH1 captures on TRC (ITR3)
// Option A (the fallback), captured at the same time if PPS is also wired there:
//   PPS     PA3  TIM2_CH4 (CN11)
//   PPS     PA2  TIM5_CH3 (CN10)
//
// Output on the debug UART (USART2 PD5/PD6, STLINK-V3 VCP, 115200 baud):
//   PPS n=<TIM4 edges> B: A=<TIM2 count/s> B=<TIM5 count/s> A-B=<d> | A: ... | flags
// and a summary every 10 PPS. Send 'r' to reset the statistics.
#include <Arduino.h>

Uart dbg(PD_6, PD_5);  // RX PD6, TX PD5

// The reference fed to the inputs. Counts per second are compared against it.
static constexpr int64_t kReferenceHz = 10000000;

// One capture channel: the last latched count, how many captures, overcaptures.
struct Capture {
  volatile uint32_t value;
  volatile uint32_t count;
  volatile uint32_t overcaptures;
};

static Capture pps_tim4;   // TIM4 CH1: the PPS edges themselves
static Capture b_tim2;     // Option B, TIM2 CH1 on TRC
static Capture b_tim5;     // Option B, TIM5 CH1 on TRC
static Capture a_tim2;     // Option A, TIM2 CH4 on PA3
static Capture a_tim5;     // Option A, TIM5 CH3 on PA2

static void PinAf(GPIO_TypeDef* port, uint32_t pin, uint32_t af) {
  port->MODER = (port->MODER & ~(3u << (pin * 2))) | (2u << (pin * 2));
  port->PUPDR &= ~(3u << (pin * 2));
  port->OSPEEDR |= 3u << (pin * 2);
  volatile uint32_t* afr = &port->AFR[pin / 8];
  *afr = (*afr & ~(0xFu << ((pin % 8) * 4))) | (af << ((pin % 8) * 4));
}

static void Take(Capture* c, uint32_t value, bool overcapture) {
  c->value = value;
  c->count = c->count + 1;
  if (overcapture) c->overcaptures = c->overcaptures + 1;
}

extern "C" void TIM4_IRQHandler(void) {
  uint32_t sr = TIM4->SR;
  if (sr & TIM_SR_CC1IF) {
    uint32_t v = TIM4->CCR1;
    Take(&pps_tim4, v, sr & TIM_SR_CC1OF);
  }
  TIM4->SR = ~(TIM_SR_CC1OF | TIM_SR_UIF);
}

extern "C" void TIM2_IRQHandler(void) {
  uint32_t sr = TIM2->SR;
  if (sr & TIM_SR_CC1IF) Take(&b_tim2, TIM2->CCR1, sr & TIM_SR_CC1OF);
  if (sr & TIM_SR_CC4IF) Take(&a_tim2, TIM2->CCR4, sr & TIM_SR_CC4OF);
  TIM2->SR = ~(TIM_SR_CC1OF | TIM_SR_CC4OF | TIM_SR_UIF);
}

extern "C" void TIM5_IRQHandler(void) {
  uint32_t sr = TIM5->SR;
  if (sr & TIM_SR_CC1IF) Take(&b_tim5, TIM5->CCR1, sr & TIM_SR_CC1OF);
  if (sr & TIM_SR_CC3IF) Take(&a_tim5, TIM5->CCR3, sr & TIM_SR_CC3OF);
  TIM5->SR = ~(TIM_SR_CC1OF | TIM_SR_CC3OF | TIM_SR_UIF);
}

// TIM2 or TIM5: count ETR in external clock mode 2, CH1 captures TRC from ITR3
// (TIM4 TRGO), and one more channel captures its own pin (Option A).
static void SetUpCounter(TIM_TypeDef* tim, int pin_channel) {
  tim->CR1 = 0;
  tim->PSC = 0;
  tim->ARR = 0xFFFFFFFF;
  tim->SMCR = TIM_SMCR_ECE | (3u << TIM_SMCR_TS_Pos);  // ETPS=0, ETF=0, SMS=0
  tim->CCMR1 = 3u << TIM_CCMR1_CC1S_Pos;               // IC1 on TRC
  if (pin_channel == 4) {
    tim->CCMR2 = 1u << TIM_CCMR2_CC4S_Pos;             // IC4 on TI4
    tim->CCER = TIM_CCER_CC1E | TIM_CCER_CC4E;
    tim->DIER = TIM_DIER_CC1IE | TIM_DIER_CC4IE;
  } else {
    tim->CCMR2 = 1u << TIM_CCMR2_CC3S_Pos;             // IC3 on TI3
    tim->CCER = TIM_CCER_CC1E | TIM_CCER_CC3E;
    tim->DIER = TIM_DIER_CC1IE | TIM_DIER_CC3IE;
  }
  tim->EGR = TIM_EGR_UG;
  tim->SR = 0;
  tim->CR1 = TIM_CR1_CEN;
}

static void SetUpTimers() {
  RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN | RCC_AHB4ENR_GPIOBEN;
  RCC->APB1LENR |= RCC_APB1LENR_TIM2EN | RCC_APB1LENR_TIM4EN |
                   RCC_APB1LENR_TIM5EN;
  (void)RCC->APB1LENR;

  PinAf(GPIOA, 5, 1);  // TIM2_ETR
  PinAf(GPIOA, 4, 2);  // TIM5_ETR
  PinAf(GPIOB, 6, 2);  // TIM4_CH1
  PinAf(GPIOA, 3, 1);  // TIM2_CH4
  PinAf(GPIOA, 2, 2);  // TIM5_CH3

  // TIM4: capture PPS on CH1, TRGO pulses on every capture.
  TIM4->CR1 = 0;
  TIM4->PSC = 0;
  TIM4->ARR = 0xFFFF;
  TIM4->CCMR1 = 1u << TIM_CCMR1_CC1S_Pos;  // IC1 on TI1, no filter
  TIM4->CCER = TIM_CCER_CC1E;              // rising edge
  TIM4->CR2 = 3u << TIM_CR2_MMS_Pos;       // compare pulse
  TIM4->DIER = TIM_DIER_CC1IE;

  SetUpCounter(TIM2, 4);
  SetUpCounter(TIM5, 3);

  TIM4->EGR = TIM_EGR_UG;
  TIM4->SR = 0;
  TIM4->CR1 = TIM_CR1_CEN;

  NVIC_SetPriority(TIM2_IRQn, 1);
  NVIC_SetPriority(TIM4_IRQn, 1);
  NVIC_SetPriority(TIM5_IRQn, 1);
  NVIC_EnableIRQ(TIM2_IRQn);
  NVIC_EnableIRQ(TIM4_IRQn);
  NVIC_EnableIRQ(TIM5_IRQn);
}

// Per-second differences of one capture channel, and their statistics.
struct Track {
  const char* name;
  Capture* source;
  uint32_t last_value;
  uint32_t last_count;
  bool primed;
  int64_t delta;      // counts in the last second, or -1 if no fresh capture
  uint32_t seconds;   // seconds with exactly one fresh capture
  uint32_t missed;    // PPS edges with no capture
  uint32_t doubled;   // PPS edges with more than one capture
  uint32_t outside;   // seconds outside the reference +-1
  int64_t worst;      // largest |delta - reference|
};

static Track tracks[] = {
    {"B.A", &b_tim2}, {"B.B", &b_tim5}, {"A.A", &a_tim2}, {"A.B", &a_tim5}};
static constexpr int kTracks = sizeof(tracks) / sizeof(tracks[0]);

static uint32_t disagree_b;  // seconds Option B's A and B differ by more than 1
static uint32_t disagree_a;
static uint32_t pairs_b;
static uint32_t pairs_a;

static void ResetStats() {
  for (Track& t : tracks) {
    t.primed = false;
    t.seconds = t.missed = t.doubled = t.outside = 0;
    t.worst = 0;
  }
  disagree_b = disagree_a = pairs_b = pairs_a = 0;
}

static void Step(Track* t) {
  uint32_t count = t->source->count;
  uint32_t value = t->source->value;
  uint32_t fresh = count - t->last_count;
  t->delta = -1;
  if (fresh == 0) {
    if (t->primed) t->missed++;
  } else if (fresh > 1) {
    if (t->primed) t->doubled++;
    t->primed = false;  // the difference spans more than one second
  } else if (t->primed) {
    t->delta = static_cast<uint32_t>(value - t->last_value);
    t->seconds++;
    int64_t error = t->delta - kReferenceHz;
    if (error < 0) error = -error;
    if (error > t->worst) t->worst = error;
    if (error > 1) t->outside++;
  } else {
    t->primed = true;
  }
  t->last_count = count;
  t->last_value = value;
}

static void Compare(const Track& a, const Track& b, uint32_t* pairs,
                    uint32_t* disagree) {
  if (a.delta < 0 || b.delta < 0) return;
  (*pairs)++;
  int64_t d = a.delta - b.delta;
  if (d > 1 || d < -1) (*disagree)++;
}

static void PrintDelta(const Track& t) {
  if (t.delta < 0) {
    dbg.printf(" %s=-", t.name);
  } else {
    dbg.printf(" %s=%lld(%+lld)", t.name, t.delta, t.delta - kReferenceHz);
  }
}

static void PrintSummary() {
  dbg.printf("SUMMARY ref=%lld Hz\r\n", kReferenceHz);
  for (const Track& t : tracks) {
    dbg.printf("  %s seconds=%lu missed=%lu doubled=%lu outside+-1=%lu "
               "worst=%lld overcaptures=%lu\r\n",
               t.name, t.seconds, t.missed, t.doubled, t.outside, t.worst,
               t.source->overcaptures);
  }
  dbg.printf("  B A-B pairs=%lu disagree>1=%lu | A A-B pairs=%lu "
             "disagree>1=%lu | TIM4 overcaptures=%lu\r\n",
             pairs_b, disagree_b, pairs_a, disagree_a, pps_tim4.overcaptures);
}

void setup() {
  dbg.begin(115200);
  delay(100);
  dbg.printf("\r\nPPS fan-out spike. SYSCLK=%lu PCLK1=%lu D2PPRE1=%lu "
             "TIMPRE=%lu\r\n",
             SystemCoreClock, HAL_RCC_GetPCLK1Freq(),
             (RCC->D2CFGR & RCC_D2CFGR_D2PPRE1) >> RCC_D2CFGR_D2PPRE1_Pos,
             (RCC->CFGR & RCC_CFGR_TIMPRE) ? 1ul : 0ul);
  SetUpTimers();
  dbg.printf("Waiting for PPS on PB6. Send 'r' to reset statistics.\r\n");
}

void loop() {
  static uint32_t seen = 0;
  static uint32_t last_edge_ms = 0;
  static uint32_t no_pps_ms = 0;

  while (dbg.available()) {
    if (dbg.read() == 'r') {
      ResetStats();
      dbg.printf("Statistics reset\r\n");
    }
  }

  uint32_t now = millis();
  uint32_t edges = pps_tim4.count;
  if (edges != seen) {
    seen = edges;
    last_edge_ms = now;
    delay(50);  // let TIM2 and TIM5 captures (and their ISRs) land
    for (Track& t : tracks) Step(&t);
    Compare(tracks[0], tracks[1], &pairs_b, &disagree_b);
    Compare(tracks[2], tracks[3], &pairs_a, &disagree_a);
    dbg.printf("PPS n=%lu", edges);
    PrintDelta(tracks[0]);
    PrintDelta(tracks[1]);
    if (tracks[0].delta >= 0 && tracks[1].delta >= 0) {
      dbg.printf(" B:A-B=%lld", tracks[0].delta - tracks[1].delta);
    }
    dbg.printf(" |");
    PrintDelta(tracks[2]);
    PrintDelta(tracks[3]);
    dbg.printf("\r\n");
    if (edges % 10 == 0) PrintSummary();
  } else if (now - last_edge_ms > 2000 && now - no_pps_ms > 2000) {
    no_pps_ms = now;
    dbg.printf("No PPS on PB6 for %lu s. TIM2 CNT=%lu TIM5 CNT=%lu\r\n",
               (now - last_edge_ms) / 1000, TIM2->CNT, TIM5->CNT);
  }
}
