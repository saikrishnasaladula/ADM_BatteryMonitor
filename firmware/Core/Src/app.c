/*
 * app.c - Intelligent Battery Monitor, prototype firmware v2.02
 * ADM Automation brief: voltage, bidirectional current, power, Ah in/out,
 * usable SoC, learned capacity (SoH), diagnostics, Modbus RTU slave.
 *
 * This file sets up its own pins, so only three lines are needed in main.c:
 *   USER CODE BEGIN Includes :  #include "app.h"
 *   USER CODE BEGIN 2        :  App_Init();
 *   USER CODE BEGIN 3        :  App_Loop();
 *
 * Wiring (STM32F103C6 Blue Pill):
 *   ADS1115   SCL -> PB6, SDA -> PB7, ADDR -> GND (0x48)
 *             A0 <- ACS758 OUT1 (raw output)      A1 <- 100k/10k divider
 *   MAX485    DI <- PA9, RO -> 1.5k -> PA10 (10k pull-up PA10 to 3.3V),
 *             DE+RE <- PA8
 *   LED       PC13 (on-board)
 *   Address   4 slide switches, each from the pin to GND:
 *             PB12 = 1, PB13 = 2, PB14 = 4, PB15 = 8  (switch ON = bit set)
 *             0 (all OFF) = use the address saved in settings (default 1)
 *             1..15       = Modbus address set by the switches
 *             15 (all ON) at power-up also starts with default comms
 *                         (115200 8E1) - recovery if comms settings are lost
 *
 * CubeMX (STM32F103C6Tx): SYS Serial Wire, RCC HSE crystal, HCLK 72 MHz,
 *   I2C1 = I2C, USART1 = Asynchronous + NVIC "USART1 global interrupt".
 * Linker script: FLASH LENGTH = 29K (top 3 KB hold settings and counters).
 * Build with -Og or -Os.
 *
 * Register map: docs/register_map.md
 */
/* Compile this file for size whatever the project optimization is, so the
   firmware fits in 29 KB even with CubeIDE's default -O0 (Debug) setting. */
#pragma GCC optimize ("Os")

#include "main.h"
#include "app.h"
#include <string.h>

extern I2C_HandleTypeDef  hi2c1;
extern UART_HandleTypeDef huart1;
#ifdef HAL_IWDG_MODULE_ENABLED            /* enable IWDG in CubeMX: watchdog ~2 s */
extern IWDG_HandleTypeDef hiwdg;
#define WATCHDOG_KICK() HAL_IWDG_Refresh(&hiwdg)
#else
#define WATCHDOG_KICK() ((void)0)
#endif

#define FW_VERSION      0x0202          /* v2.02 */

/* ---------- flash layout (STM32F103C6: 32 KB, 1 KB pages) ---------- */
#define FLASH_ACC_A     0x08007400UL    /* accumulator log, page A */
#define FLASH_ACC_B     0x08007800UL    /* accumulator log, page B */
#define FLASH_CFG       0x08007C00UL    /* configuration           */
#define FLASH_PAGE      1024U

#define CFG_MAGIC       0xB5A70002UL
#define ACC_MAGIC       0xACC00002UL

#define ADS_ADDR        (0x48 << 1)

/* ---------- pins (set up by App_Init, no CubeMX labels needed) ---------- */
#define LED_PORT        GPIOC
#define LED_PIN         GPIO_PIN_13
#define DE_PORT         GPIOA           /* MAX485 DE + RE */
#define DE_PIN          GPIO_PIN_8
#define ADDR_PORT       GPIOB           /* address switches PB12..PB15 */
#define ADDR_PINS       (GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)
#define MEASURE_MS      80              /* 12.5 measurements per second (>= 10, brief 7.4.1) */
#define I_RATED_mA      50000
#define V_MIN_mV        18000
#define V_MAX_mV        32000
#define V_PRESENT_mV    1000            /* below this no battery is connected:
                                           current is forced to 0 A */
#define Q_PER_MAH       3600000LL       /* charge unit is mA*ms */

/* ============================== configuration ============================ */
typedef struct {
  uint32_t magic;
  uint16_t slave, baud_code, parity, stop_bits;
  uint32_t cap_mAh;          /* nominal capacity                        */
  uint32_t lcap_mAh;         /* learned usable capacity (SoH)           */
  uint16_t ceff_x10;         /* charge efficiency, 0.1 %                */
  uint16_t chem;             /* 0 lead-acid, 1 LiFePO4, 2 Li-ion NMC    */
  uint16_t cells;
  uint16_t vfull_mV;         /* full: V >= this ...                     */
  uint16_t itail_mA;         /* ... and 0 <= charge current <= this     */
  uint16_t full_hold_s;      /* ... for this long                       */
  uint16_t vempty_mV;        /* empty: V <= this while discharging ...  */
  uint16_t empty_hold_s;     /* ... for this long                       */
  uint16_t acs_x10;          /* current sensor sensitivity, 0.1 mV/A    */
  uint16_t zero_mV;          /* sensor output at 0 A                    */
  uint16_t iinv;             /* 1 = reverse current sign                */
  uint16_t vdiv_x1000;       /* voltage divider ratio x1000             */
  uint16_t idead_mA;         /* |I| below this reads as 0               */
  uint16_t iself_mA;         /* monitor supply drawn outside sensor     */
  uint16_t rest_min;         /* OCV correction after rest, 0 = off      */
  uint16_t save_min;         /* max minutes between accumulator saves   */
  uint16_t vgain_x10000;     /* voltage calibration gain                */
  uint16_t igain_x10000;     /* current calibration gain                */
  uint32_t checksum;
} Config_t;

static Config_t cfg;

static void cfg_defaults(Config_t *c)
{
  memset(c, 0, sizeof(*c));
  c->slave = 1;   c->baud_code = 4;  c->parity = 1;  c->stop_bits = 1;  /* 115200 8E1 */
  c->cap_mAh = 10000;  c->lcap_mAh = 10000;  c->ceff_x10 = 990;
  c->chem = 1;  c->cells = 8;                   /* 8S LiFePO4 = 25.6 V nominal */
  c->vfull_mV = 28000;  c->itail_mA = 300;  c->full_hold_s = 60;
  c->vempty_mV = 22000; c->empty_hold_s = 10;
  c->acs_x10 = 264;  c->zero_mV = 1650;  c->iinv = 0;   /* ACS758-050B at 3.3 V */
  c->vdiv_x1000 = 11000;                        /* 100k / 10k */
  c->idead_mA = 30;  c->iself_mA = 0;  c->rest_min = 0;  c->save_min = 10;
  c->vgain_x10000 = 10000;  c->igain_x10000 = 10000;
}

static int cfg_valid(const Config_t *c)
{
  return c->slave >= 1 && c->slave <= 247 && c->baud_code <= 4 && c->parity <= 2 &&
         c->stop_bits >= 1 && c->stop_bits <= 2 &&
         c->cap_mAh >= 100 && c->cap_mAh <= 2000000 &&
         c->lcap_mAh >= 100 && c->lcap_mAh <= 2000000 &&
         c->ceff_x10 >= 500 && c->ceff_x10 <= 1000 && c->chem <= 2 &&
         c->cells >= 1 && c->cells <= 32 &&
         c->vfull_mV >= 1000 && c->vempty_mV >= 500 && c->vempty_mV < c->vfull_mV &&
         c->full_hold_s >= 1 && c->full_hold_s <= 3600 &&
         c->empty_hold_s >= 1 && c->empty_hold_s <= 3600 &&
         c->acs_x10 >= 10 && c->acs_x10 <= 2000 && c->zero_mV <= 5000 && c->iinv <= 1 &&
         c->vdiv_x1000 >= 1000 && c->idead_mA <= 10000 && c->iself_mA <= 1000 &&
         c->rest_min <= 1440 && c->save_min >= 1 && c->save_min <= 120 &&
         c->vgain_x10000 >= 9000 && c->vgain_x10000 <= 11000 &&
         c->igain_x10000 >= 9000 && c->igain_x10000 <= 11000;
}

/* ============================== flash helpers ============================ */
static uint16_t status = 0, diag = 0;

#define DG_ADS_FAIL   (1u << 0)   /* ADS1115 not answering               */
#define DG_I_SENSOR   (1u << 1)   /* current sensor output at a rail     */
#define DG_V_LOW      (1u << 2)   /* battery below 18 V                  */
#define DG_V_HIGH     (1u << 3)   /* battery above 32 V                  */
#define DG_V_OPEN     (1u << 4)   /* < 1 V: divider open / no battery    */
#define DG_I_OVER     (1u << 5)   /* |I| above 50 A rating               */
#define DG_CFG_CRC    (1u << 6)   /* no valid saved config, defaults used*/
#define DG_ACC_LOST   (1u << 7)   /* no valid accumulators at power-up   */
#define DG_FLASH_ERR  (1u << 8)   /* flash write failed                  */

#define ST_CHARGING   (1u << 0)
#define ST_DISCHARGE  (1u << 1)
#define ST_RESTING    (1u << 2)
#define ST_FULL       (1u << 3)   /* full detected, no discharge since   */
#define ST_EMPTY      (1u << 4)   /* empty detected, no charge since     */
#define ST_SOC_CAL    (1u << 5)   /* SoC calibrated by a full/empty event*/
#define ST_LEARNING   (1u << 6)   /* measuring capacity since last full  */

static uint32_t checksum32(const void *p, uint32_t words)
{
  const uint32_t *w = (const uint32_t *)p;
  uint32_t s = 0x12345678UL;
  for (uint32_t i = 0; i < words; i++) s = ((s << 5) | (s >> 27)) ^ w[i];
  return s;
}

static int flash_write(uint32_t addr, const void *data, uint32_t bytes, int erase)
{
  HAL_StatusTypeDef st = HAL_OK;
  HAL_FLASH_Unlock();
  if (erase) {
    FLASH_EraseInitTypeDef e = {0};
    uint32_t err = 0;
    e.TypeErase = FLASH_TYPEERASE_PAGES;
    e.PageAddress = addr;
    e.NbPages = 1;
    st = HAL_FLASHEx_Erase(&e, &err);
  }
  const uint32_t *w = (const uint32_t *)data;
  for (uint32_t i = 0; i < bytes / 4 && st == HAL_OK; i++)
    st = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr + 4 * i, w[i]);
  HAL_FLASH_Lock();
  if (st != HAL_OK) diag |= DG_FLASH_ERR;
  return st == HAL_OK;
}

static void cfg_load(void)
{
  const Config_t *f = (const Config_t *)FLASH_CFG;
  if (f->magic == CFG_MAGIC && f->checksum == checksum32(f, sizeof(Config_t) / 4 - 1) && cfg_valid(f)) {
    cfg = *f;
  } else {
    cfg_defaults(&cfg);
    diag |= DG_CFG_CRC;
  }
}

static int cfg_save(void)
{
  cfg.magic = CFG_MAGIC;
  cfg.checksum = checksum32(&cfg, sizeof(Config_t) / 4 - 1);
  int ok = flash_write(FLASH_CFG, &cfg, sizeof(cfg), 1);
  if (ok) diag &= ~DG_CFG_CRC;
  return ok;
}

/* ============================== accumulators ============================= */
/* Charge in mA*ms (int64: no rounding drift, ~290 million Ah range). */
static int64_t rem_q = 0;           /* usable charge remaining          */
static int64_t out_since_full_q = 0;/* net charge out since last full   */
static int64_t in_q = 0, out_q = 0; /* totals: charge returned / used   */
static uint16_t full_count = 0;

typedef struct {
  uint32_t magic, seq;
  int64_t  rem_q, out_since_full_q, in_q, out_q;
  uint16_t flags, full_count;      /* flags: bit0 learning, bit1 soc calibrated */
  uint32_t checksum;
} AccRec_t;                         /* 48 bytes -> 21 records per page */

#define ACC_PER_PAGE (FLASH_PAGE / sizeof(AccRec_t))

static uint32_t acc_seq = 0, acc_page = FLASH_ACC_A, acc_slot = ACC_PER_PAGE;
static int64_t  saved_rem_q = 0;
static uint32_t last_save_ms = 0;

static int acc_rec_ok(const AccRec_t *r)
{
  return r->magic == ACC_MAGIC && r->checksum == checksum32(r, sizeof(AccRec_t) / 4 - 1);
}

/* Finds the newest valid record in either page. Returns 1 if found. */
static int acc_restore(void)
{
  const uint32_t pages[2] = { FLASH_ACC_A, FLASH_ACC_B };
  const AccRec_t *best = NULL;
  for (int p = 0; p < 2; p++) {
    for (uint32_t s = 0; s < ACC_PER_PAGE; s++) {
      const AccRec_t *r = (const AccRec_t *)(pages[p] + s * sizeof(AccRec_t));
      if (acc_rec_ok(r) && (!best || r->seq > best->seq)) {
        best = r;
        acc_page = pages[p];
        acc_slot = s + 1;
      }
    }
  }
  if (!best) {                      /* nothing stored: next save erases page A */
    acc_page = FLASH_ACC_B;
    acc_slot = ACC_PER_PAGE;
    return 0;
  }
  acc_seq = best->seq;
  rem_q = best->rem_q;
  out_since_full_q = best->out_since_full_q;
  in_q = best->in_q;
  out_q = best->out_q;
  full_count = best->full_count;
  if (best->flags & 1) status |= ST_LEARNING;
  if (best->flags & 2) status |= ST_SOC_CAL;
  return 1;
}

/* Appends one record. Erases the other page only when this one is full,
   so a valid older record always survives a power cut during erase. */
static void acc_save(void)
{
  AccRec_t r;
  memset(&r, 0, sizeof(r));
  r.magic = ACC_MAGIC;
  r.seq = ++acc_seq;
  r.rem_q = rem_q;  r.out_since_full_q = out_since_full_q;
  r.in_q = in_q;    r.out_q = out_q;
  r.flags = ((status & ST_LEARNING) ? 1 : 0) | ((status & ST_SOC_CAL) ? 2 : 0);
  r.full_count = full_count;
  r.checksum = checksum32(&r, sizeof(r) / 4 - 1);

  int erase = 0;
  if (acc_slot >= ACC_PER_PAGE) {
    acc_page = (acc_page == FLASH_ACC_A) ? FLASH_ACC_B : FLASH_ACC_A;
    acc_slot = 0;
    erase = 1;
  }
  if (flash_write(acc_page + acc_slot * sizeof(AccRec_t), &r, sizeof(r), erase))
    acc_slot++;
  else
    acc_slot = ACC_PER_PAGE;        /* move to a fresh page next time */

  saved_rem_q = rem_q;
  last_save_ms = HAL_GetTick();
}

/* ============================== measurement ============================== */
static float v_mV = 0, i_meas_mA = 0, i_batt_mA = 0, sensor_mV = 0;
static uint16_t sample_rate = 0;
static uint32_t meas_next = 0, meas_prev = 0;   /* fixed-rate measurement schedule */

static int ads_read_mV(uint8_t ch, float *mV)
{
  uint16_t c = 0xC1E3 | (ch << 12);          /* single-shot, +/-6.144 V, 860 SPS */
  uint8_t d[2] = { c >> 8, c & 0xFF };
  if (HAL_I2C_Mem_Write(&hi2c1, ADS_ADDR, 0x01, 1, d, 2, 10) != HAL_OK) return 0;
  HAL_Delay(2);
  if (HAL_I2C_Mem_Read(&hi2c1, ADS_ADDR, 0x00, 1, d, 2, 10) != HAL_OK) return 0;
  *mV = (int16_t)((d[0] << 8) | d[1]) * 0.1875f;
  return 1;
}

static int ads_avg_mV(uint8_t ch, int n, float *mV)
{
  float sum = 0, v;
  for (int k = 0; k < n; k++) {
    if (!ads_read_mV(ch, &v)) return 0;
    sum += v;
  }
  *mV = sum / n;
  return 1;
}

static int measure(void)
{
  float a0, a1;
  if (!ads_avg_mV(0, 8, &a0) || !ads_avg_mV(1, 4, &a1)) {
    diag |= DG_ADS_FAIL;
    return 0;
  }
  diag &= ~(DG_ADS_FAIL | DG_I_SENSOR | DG_V_LOW | DG_V_HIGH | DG_V_OPEN | DG_I_OVER);

  sensor_mV = a0;
  float i = (a0 - cfg.zero_mV) * 10000.0f / cfg.acs_x10 * (cfg.igain_x10000 / 10000.0f);
  if (cfg.iinv) i = -i;
  if (i < cfg.idead_mA && i > -(float)cfg.idead_mA) i = 0;
  i_meas_mA = i;                               /* what flows through the sensor */
  i_batt_mA = i - cfg.iself_mA;                /* battery current incl. our own supply */

  v_mV = a1 * cfg.vdiv_x1000 / 1000.0f * (cfg.vgain_x10000 / 10000.0f);

  /* No voltage = no battery connected, so no current can flow. Ignore any
     reading (sensor offset or noise) so it is not shown, counted into Ah,
     or used for power, runtime or full/empty detection. */
  if (v_mV < V_PRESENT_mV) {
    i_meas_mA = 0;
    i_batt_mA = 0;
  }

  if (a0 < 100.0f || a0 > 2.0f * cfg.zero_mV - 100.0f) diag |= DG_I_SENSOR;
  if (v_mV < V_PRESENT_mV)       diag |= DG_V_OPEN;
  else if (v_mV < V_MIN_mV)      diag |= DG_V_LOW;
  if (v_mV > V_MAX_mV)           diag |= DG_V_HIGH;
  if (i > I_RATED_mA || i < -I_RATED_mA) diag |= DG_I_OVER;
  return 1;
}

/* ============================== SoC / SoH ================================ */
static const int16_t ocv_table[3][11] = {          /* resting cell mV, 0..100 % */
  { 1885, 1918, 1943, 1968, 1993, 2017, 2040, 2062, 2083, 2103, 2122 },  /* lead-acid */
  { 2500, 3000, 3200, 3220, 3250, 3260, 3270, 3300, 3320, 3350, 3400 },  /* LiFePO4   */
  { 3300, 3680, 3740, 3770, 3790, 3820, 3870, 3920, 3980, 4060, 4200 },  /* NMC       */
};

static float ocv_soc(float pack_mV)
{
  const int16_t *t = ocv_table[cfg.chem];
  float cell = pack_mV / cfg.cells;
  if (cell <= t[0])  return 0.0f;
  if (cell >= t[10]) return 1.0f;
  for (int k = 0; k < 10; k++)
    if (cell < t[k + 1]) return (k + (cell - t[k]) / (float)(t[k + 1] - t[k])) / 10.0f;
  return 1.0f;
}

static int64_t lcap_q(void) { return (int64_t)cfg.lcap_mAh * Q_PER_MAH; }

static uint32_t full_ms = 0, empty_ms = 0, rest_ms = 0;
static uint8_t rest_done = 0;

static void update_soc(uint32_t dt)
{
  /* state from the sensor current (load / charger activity) */
  status &= ~(ST_CHARGING | ST_DISCHARGE | ST_RESTING);
  if (i_meas_mA > 0)      { status |= ST_CHARGING;  status &= ~ST_EMPTY; }
  else if (i_meas_mA < 0) { status |= ST_DISCHARGE; status &= ~ST_FULL;  }
  else                      status |= ST_RESTING;

  /* coulomb counting on battery current */
  int64_t dq = (int64_t)(i_batt_mA >= 0 ? i_batt_mA + 0.5f : i_batt_mA - 0.5f) * dt;
  int64_t dq_eff = dq;
  if (dq > 0) { in_q += dq;  dq_eff = dq * cfg.ceff_x10 / 1000; }
  else        { out_q -= dq; }
  rem_q += dq_eff;
  if (rem_q < 0) rem_q = 0;
  if (rem_q > lcap_q()) rem_q = lcap_q();
  if (status & ST_LEARNING) out_since_full_q -= dq_eff;

  /* full: voltage high and charge current tapered (FR6) */
  if (v_mV >= cfg.vfull_mV && i_meas_mA >= 0 && i_meas_mA <= cfg.itail_mA) {
    full_ms += dt;
    if (full_ms >= cfg.full_hold_s * 1000UL && !(status & ST_FULL)) {
      rem_q = lcap_q();
      out_since_full_q = 0;
      status |= ST_FULL | ST_SOC_CAL | ST_LEARNING;
      full_count++;
      acc_save();
    }
  } else {
    full_ms = 0;
  }

  /* empty: usable discharge limit reached (FR7), learn capacity (SoH) */
  if (v_mV <= cfg.vempty_mV && i_meas_mA < 0) {
    empty_ms += dt;
    if (empty_ms >= cfg.empty_hold_s * 1000UL && !(status & ST_EMPTY)) {
      if (status & ST_LEARNING) {
        int64_t learned = out_since_full_q / Q_PER_MAH;
        int64_t lo = cfg.cap_mAh / 10, hi = (int64_t)cfg.cap_mAh * 12 / 10;
        if (learned < lo) learned = lo;
        if (learned > hi) learned = hi;
        cfg.lcap_mAh = (uint32_t)learned;
        cfg_save();
      }
      rem_q = 0;
      status = (status | ST_EMPTY | ST_SOC_CAL) & ~ST_LEARNING;
      acc_save();
    }
  } else {
    empty_ms = 0;
  }

  /* optional OCV correction after a long rest */
  if (cfg.rest_min && i_meas_mA == 0) {
    rest_ms += dt;
    if (!rest_done && rest_ms >= cfg.rest_min * 60000UL) {
      rem_q = (int64_t)(ocv_soc(v_mV) * lcap_q());
      rest_done = 1;
    }
  } else {
    rest_ms = 0;
    rest_done = 0;
  }

  /* save accumulators: after >= 1 % change (at most once a minute),
     or every save_min minutes if anything changed (FR8, FR9) */
  int64_t change = rem_q - saved_rem_q;
  if (change < 0) change = -change;
  uint32_t since = HAL_GetTick() - last_save_ms;
  if ((change >= lcap_q() / 100 && since >= 60000UL) ||
      (change > 0 && since >= cfg.save_min * 60000UL))
    acc_save();
}

/* ============================== Modbus RTU =============================== */
static uint8_t  mb_rx[64], mb_frame[64];
static volatile uint16_t mb_len = 0;
static volatile uint8_t  mb_ready = 0;
static uint16_t mb_crc_err = 0;
static uint8_t  restart_pending = 0;
static uint8_t  addr_switches = 0;      /* PB12..PB15 value, 0..15 */
static uint8_t  slave_addr = 1;         /* address in use right now */

/* Reads the 4 address switches: switch ON pulls the pin to GND = bit set */
static uint8_t read_addr_switches(void)
{
  uint8_t v = 0;
  if (HAL_GPIO_ReadPin(ADDR_PORT, GPIO_PIN_12) == GPIO_PIN_RESET) v |= 1;
  if (HAL_GPIO_ReadPin(ADDR_PORT, GPIO_PIN_13) == GPIO_PIN_RESET) v |= 2;
  if (HAL_GPIO_ReadPin(ADDR_PORT, GPIO_PIN_14) == GPIO_PIN_RESET) v |= 4;
  if (HAL_GPIO_ReadPin(ADDR_PORT, GPIO_PIN_15) == GPIO_PIN_RESET) v |= 8;
  return v;
}

/* Switches 1..15 set the address; 0 (all OFF) uses the saved setting */
static void update_address(void)
{
  addr_switches = read_addr_switches();
  slave_addr = addr_switches ? addr_switches : (uint8_t)cfg.slave;
}

static uint16_t crc16(const uint8_t *b, uint16_t n)
{
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= *b++;
    for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

static void mb_send(uint8_t *b, uint16_t n)
{
  uint16_t c = crc16(b, n);
  b[n++] = c & 0xFF;
  b[n++] = c >> 8;
  HAL_GPIO_WritePin(DE_PORT, DE_PIN, GPIO_PIN_SET);
  HAL_UART_Transmit(&huart1, b, n, 100);
  HAL_GPIO_WritePin(DE_PORT, DE_PIN, GPIO_PIN_RESET);
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{
  if (huart == &huart1 && !mb_ready) {
    memcpy(mb_frame, mb_rx, size);
    mb_len = size;
    mb_ready = 1;
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) { (void)huart; }

#define HI(x) ((uint16_t)((uint32_t)(x) >> 16))
#define LO(x) ((uint16_t)((uint32_t)(x) & 0xFFFF))

static uint32_t mAh(int64_t q) { return (uint32_t)(q / Q_PER_MAH); }

/* Reads one register. Returns 0 if the address does not exist. */
static int reg_read(uint16_t a, uint16_t *v)
{
  int32_t  i  = (int32_t)(i_batt_mA >= 0 ? i_batt_mA + 0.5f : i_batt_mA - 0.5f);
  int32_t  p  = (int32_t)(v_mV * i_batt_mA / 1000.0f);
  uint32_t up = HAL_GetTick() / 1000;
  uint16_t run = 0xFFFF;
  if (i_batt_mA < -(float)cfg.idead_mA) {
    float min = (float)rem_q / Q_PER_MAH / -i_batt_mA * 60.0f;
    run = min > 65534.0f ? 65534 : (uint16_t)min;
  }
  switch (a) {
    case 0:  *v = FW_VERSION; break;
    case 1:  *v = status; break;
    case 2:  *v = diag; break;
    case 3:  *v = (uint16_t)(v_mV > 65535 ? 65535 : v_mV); break;
    case 4:  *v = HI(i); break;
    case 5:  *v = LO(i); break;
    case 6:  *v = HI(p); break;
    case 7:  *v = LO(p); break;
    case 8:  *v = (uint16_t)(rem_q * 10000 / lcap_q()); break;
    case 9:  *v = HI(mAh(rem_q)); break;
    case 10: *v = LO(mAh(rem_q)); break;
    case 11: *v = HI(mAh(out_q)); break;
    case 12: *v = LO(mAh(out_q)); break;
    case 13: *v = HI(mAh(in_q)); break;
    case 14: *v = LO(mAh(in_q)); break;
    case 15: *v = (uint16_t)((uint64_t)cfg.lcap_mAh * 10000 / cfg.cap_mAh); break;
    case 16: *v = HI(cfg.lcap_mAh); break;
    case 17: *v = LO(cfg.lcap_mAh); break;
    case 18: *v = run; break;
    case 19: *v = (uint16_t)(sensor_mV < 0 ? 0 : sensor_mV); break;
    case 20: *v = (uint16_t)(mAh(out_q) * 10 / cfg.cap_mAh); break;
    case 21: *v = full_count; break;
    case 22: *v = HI(up); break;
    case 23: *v = LO(up); break;
    case 24: *v = mb_crc_err; break;
    case 25: *v = sample_rate; break;
    case 26: *v = addr_switches; break;
    case 27: *v = slave_addr; break;

    case 100: *v = cfg.slave; break;
    case 101: *v = cfg.baud_code; break;
    case 102: *v = cfg.parity; break;
    case 103: *v = cfg.stop_bits; break;
    case 104: *v = HI(cfg.cap_mAh); break;
    case 105: *v = LO(cfg.cap_mAh); break;
    case 106: *v = cfg.ceff_x10; break;
    case 107: *v = cfg.chem; break;
    case 108: *v = cfg.cells; break;
    case 109: *v = cfg.vfull_mV; break;
    case 110: *v = cfg.itail_mA; break;
    case 111: *v = cfg.full_hold_s; break;
    case 112: *v = cfg.vempty_mV; break;
    case 113: *v = cfg.empty_hold_s; break;
    case 114: *v = cfg.acs_x10; break;
    case 115: *v = cfg.zero_mV; break;
    case 116: *v = cfg.iinv; break;
    case 117: *v = cfg.vdiv_x1000; break;
    case 118: *v = cfg.idead_mA; break;
    case 119: *v = cfg.iself_mA; break;
    case 120: *v = cfg.rest_min; break;
    case 121: *v = cfg.save_min; break;
    case 122: *v = HI(cfg.lcap_mAh); break;
    case 123: *v = LO(cfg.lcap_mAh); break;
    case 124: *v = cfg.vgain_x10000; break;
    case 125: *v = cfg.igain_x10000; break;

    case 200: *v = 0; break;
    case 201: *v = (uint16_t)(rem_q * 10000 / lcap_q()); break;
    default: return 0;
  }
  return 1;
}

/* Writes one configuration register into c. Returns 0 if not writable. */
static int cfg_write(Config_t *c, uint16_t a, uint16_t v)
{
  switch (a) {
    case 100: c->slave = v; break;
    case 101: c->baud_code = v; break;
    case 102: c->parity = v; break;
    case 103: c->stop_bits = v; break;
    case 104: c->cap_mAh = (c->cap_mAh & 0xFFFF) | ((uint32_t)v << 16); break;
    case 105: c->cap_mAh = (c->cap_mAh & 0xFFFF0000UL) | v; break;
    case 106: c->ceff_x10 = v; break;
    case 107: c->chem = v; break;
    case 108: c->cells = v; break;
    case 109: c->vfull_mV = v; break;
    case 110: c->itail_mA = v; break;
    case 111: c->full_hold_s = v; break;
    case 112: c->vempty_mV = v; break;
    case 113: c->empty_hold_s = v; break;
    case 114: c->acs_x10 = v; break;
    case 115: c->zero_mV = v; break;
    case 116: c->iinv = v; break;
    case 117: c->vdiv_x1000 = v; break;
    case 118: c->idead_mA = v; break;
    case 119: c->iself_mA = v; break;
    case 120: c->rest_min = v; break;
    case 121: c->save_min = v; break;
    case 122: c->lcap_mAh = (c->lcap_mAh & 0xFFFF) | ((uint32_t)v << 16); break;
    case 123: c->lcap_mAh = (c->lcap_mAh & 0xFFFF0000UL) | v; break;
    case 124: c->vgain_x10000 = v; break;
    case 125: c->igain_x10000 = v; break;
    default: return 0;
  }
  return 1;
}

/* Executes a command written to register 200. Returns 0 if invalid. */
static int run_command(uint16_t cmd)
{
  float z;
  switch (cmd) {
    case 1: return cfg_save();                                    /* save config     */
    case 2: if (!ads_avg_mV(0, 64, &z)) return 0;                 /* zero current    */
            cfg.zero_mV = (uint16_t)(z + 0.5f); return 1;
    case 3: rem_q = lcap_q(); out_since_full_q = 0;               /* set SoC 100 %   */
            status = (status | ST_FULL | ST_SOC_CAL | ST_LEARNING) & ~ST_EMPTY;
            acc_save(); return 1;
    case 4: rem_q = 0; status = (status | ST_EMPTY) & ~ST_LEARNING; /* set SoC 0 %   */
            acc_save(); return 1;
    case 5: in_q = out_q = 0; full_count = 0; acc_save(); return 1; /* reset Ah totals */
    case 6: { uint8_t s = cfg.slave; cfg_defaults(&cfg); cfg.slave = s; return 1; }
    case 7: restart_pending = 1; return 1;                        /* restart         */
    case 8: cfg.lcap_mAh = cfg.cap_mAh; return 1;                 /* reset SoH       */
    case 9: acc_save(); return 1;                                 /* save accum. now */
    default: return 0;
  }
}

static void mb_exception(uint8_t fc, uint8_t code)
{
  uint8_t b[5] = { slave_addr, (uint8_t)(fc | 0x80), code };
  mb_send(b, 3);
}

static void mb_process(const uint8_t *f, uint16_t n)
{
  if (n < 8) return;
  if (crc16(f, n - 2) != (f[n - 2] | (f[n - 1] << 8))) { mb_crc_err++; return; }
  uint8_t addr = f[0], fc = f[1];
  if (addr != slave_addr && addr != 0) return;
  int reply = (addr != 0);                       /* 0 = broadcast: act, don't answer */
  uint16_t start = (f[2] << 8) | f[3];
  uint16_t val   = (f[4] << 8) | f[5];
  static uint8_t out[8 + 2 * 60];

  if (fc == 3 || fc == 4) {                      /* read registers */
    if (!reply) return;
    if (val == 0 || val > 60) { mb_exception(fc, 3); return; }
    out[0] = slave_addr; out[1] = fc; out[2] = val * 2;
    for (uint16_t k = 0; k < val; k++) {
      uint16_t r;
      if (!reg_read(start + k, &r)) { mb_exception(fc, 2); return; }
      out[3 + 2 * k] = r >> 8;
      out[4 + 2 * k] = r & 0xFF;
    }
    mb_send(out, 3 + val * 2);
    return;
  }

  if (fc == 6 || fc == 16) {                     /* write register(s) */
    uint16_t count = 1;
    const uint8_t *data = &f[4];
    if (fc == 16) {
      count = val;
      if (count == 0 || count > 60 || f[6] != count * 2 || n < 9 + count * 2) {
        if (reply) mb_exception(fc, 3);
        return;
      }
      data = &f[7];
    }
    Config_t tmp = cfg;
    float soc_frac = (float)rem_q / lcap_q();
    int cfg_touched = 0;
    for (uint16_t k = 0; k < count; k++) {
      uint16_t a = start + k, v = (data[2 * k] << 8) | data[2 * k + 1];
      if (a >= 100 && a <= 125) { cfg_write(&tmp, a, v); cfg_touched = 1; }
      else if (a == 200) {
        if (!run_command(v)) { if (reply) mb_exception(fc, 4); return; }
        tmp = cfg;                               /* command may have changed cfg */
      }
      else if (a == 201) {
        if (v > 10000) { if (reply) mb_exception(fc, 3); return; }
        rem_q = lcap_q() * v / 10000;
        soc_frac = (float)v / 10000.0f;
        acc_save();
      }
      else { if (reply) mb_exception(fc, 2); return; }
    }
    if (cfg_touched) {
      if (!cfg_valid(&tmp)) { if (reply) mb_exception(fc, 3); return; }
      cfg = tmp;                                 /* applied now, SAVE (cmd 1) keeps it */
      rem_q = (int64_t)(soc_frac * lcap_q());    /* keep SoC % if capacity changed   */
    }
    if (!reply) return;
    memcpy(out, f, 6);                           /* FC06 echoes, FC16 echoes 6 bytes */
    mb_send(out, 6);
  } else if (reply) {
    mb_exception(fc, 1);
  }
}

static void uart_apply(void)
{
  static const uint32_t baud[5] = { 9600, 19200, 38400, 57600, 115200 };
  huart1.Init.BaudRate   = baud[cfg.baud_code];
  huart1.Init.Parity     = cfg.parity == 1 ? UART_PARITY_EVEN : cfg.parity == 2 ? UART_PARITY_ODD : UART_PARITY_NONE;
  huart1.Init.WordLength = cfg.parity ? UART_WORDLENGTH_9B : UART_WORDLENGTH_8B;
  huart1.Init.StopBits   = cfg.stop_bits == 2 ? UART_STOPBITS_2 : UART_STOPBITS_1;
  HAL_UART_Init(&huart1);
}

/* ============================== main hooks =============================== */
void App_Init(void)
{
  GPIO_InitTypeDef g = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  HAL_GPIO_WritePin(DE_PORT, DE_PIN, GPIO_PIN_RESET);   /* RS485: listen */
  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);   /* LED off       */

  g.Mode = GPIO_MODE_OUTPUT_PP;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_HIGH;
  g.Pin = DE_PIN;   HAL_GPIO_Init(DE_PORT, &g);
  g.Pin = LED_PIN;  HAL_GPIO_Init(LED_PORT, &g);

  g.Mode = GPIO_MODE_INPUT;                             /* address switches */
  g.Pull = GPIO_PULLUP;
  g.Pin = ADDR_PINS; HAL_GPIO_Init(ADDR_PORT, &g);

  g.Mode = GPIO_MODE_INPUT;                             /* PA10 = USART1 RX: 5 V tolerant */
  g.Pull = GPIO_NOPULL;                                 /* only with no internal pull     */
  g.Pin = GPIO_PIN_10; HAL_GPIO_Init(GPIOA, &g);

#ifdef HAL_IWDG_MODULE_ENABLED
  __HAL_DBGMCU_FREEZE_IWDG();          /* watchdog pauses while the debugger halts */
#endif

  cfg_load();
  HAL_Delay(5);                         /* let the switch pull-ups settle */
  update_address();
  if (addr_switches == 15) {            /* all ON at power-up: default comms */
    cfg.baud_code = 4; cfg.parity = 1; cfg.stop_bits = 1;
  }
  uart_apply();
  HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);

  measure();
  if (!acc_restore()) {                 /* first start: estimate from resting voltage */
    diag |= DG_ACC_LOST;
    rem_q = (int64_t)(ocv_soc(v_mV) * lcap_q());
  }
  saved_rem_q = rem_q;
  last_save_ms = HAL_GetTick();
  meas_prev = meas_next = HAL_GetTick();

  HAL_UARTEx_ReceiveToIdle_IT(&huart1, mb_rx, sizeof(mb_rx));
}

void App_Loop(void)
{
  static uint32_t led = 0, rate_t = 0;
  static uint16_t rate_n = 0;
  uint32_t now = HAL_GetTick();

  WATCHDOG_KICK();
  if (mb_ready) {
    mb_process(mb_frame, mb_len);
    mb_ready = 0;
    if (restart_pending) { HAL_Delay(20); NVIC_SystemReset(); }
  }
  if (huart1.RxState == HAL_UART_STATE_READY)
    HAL_UARTEx_ReceiveToIdle_IT(&huart1, mb_rx, sizeof(mb_rx));

  /* Fixed schedule: start a measurement every MEASURE_MS regardless of how
     long the previous one took; dt is the real time between measurements. */
  if ((int32_t)(now - meas_next) >= 0) {
    meas_next += MEASURE_MS;
    if ((int32_t)(now - meas_next) > (int32_t)(5 * MEASURE_MS)) meas_next = now + MEASURE_MS;
    uint32_t dt = now - meas_prev;
    meas_prev = now;
    if (measure()) { update_soc(dt); rate_n++; }
  }
  if (now - rate_t >= 1000) { sample_rate = rate_n; rate_n = 0; rate_t = now; }

  /* LED: slow blink = OK, fast = diagnostic fault present */
  uint32_t blink = (diag & (DG_ADS_FAIL | DG_I_SENSOR | DG_FLASH_ERR)) ? 150 : 1000;
  if (now - led >= blink) {
    led = now;
    HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    update_address();                   /* switches can be changed while running */
  }
}
