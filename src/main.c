#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_log.h>
#include <esp_task_wdt.h>
#include <esp_timer.h>
#include <math.h>

#include "colors.h"

#define khz(__khz__) (__khz__ * 1000)
#define mhz(__mhz__) (__mhz__ * khz(1000))
#define array_size(__ARRAY__) (sizeof(__ARRAY__) / sizeof(__ARRAY__[0]))
#define sleep_ms(__us__) (vTaskDelay(__us__ / portTICK_PERIOD_MS))

#define GC9A01A_ADDR 0x20

#define SPI_BUS_PIN_MISO GPIO_NUM_12  // Not used
#define SPI_BUS_PIN_CS GPIO_NUM_15
#define SCREEN_PIN_DC GPIO_NUM_2
#define SPI_BUS_PIN_MOSI GPIO_NUM_13
#define SPI_BUS_PIN_CLK GPIO_NUM_14

#define GC9A01A_TFTWIDTH 240   ///< Display width in pixels
#define GC9A01A_TFTHEIGHT 240  ///< Display height in pixels

#define GC9A01A_SWRESET 0x01    ///< Software Reset (maybe, not documented)
#define GC9A01A_RDDID 0x04      ///< Read display identification information
#define GC9A01A_RDDST 0x09      ///< Read Display Status
#define GC9A01A_SLPIN 0x10      ///< Enter Sleep Mode
#define GC9A01A_SLPOUT 0x11     ///< Sleep Out
#define GC9A01A_PTLON 0x12      ///< Partial Mode ON
#define GC9A01A_NORON 0x13      ///< Normal Display Mode ON
#define GC9A01A_INVOFF 0x20     ///< Display Inversion OFF
#define GC9A01A_INVON 0x21      ///< Display Inversion ON
#define GC9A01A_DISPOFF 0x28    ///< Display OFF
#define GC9A01A_DISPON 0x29     ///< Display ON
#define GC9A01A_CASET 0x2A      ///< Column Address Set
#define GC9A01A_RASET 0x2B      ///< Row Address Set
#define GC9A01A_RAMWR 0x2C      ///< Memory Write
#define GC9A01A_PTLAR 0x30      ///< Partial Area
#define GC9A01A_VSCRDEF 0x33    ///< Vertical Scrolling Definition
#define GC9A01A_TEOFF 0x34      ///< Tearing Effect Line OFF
#define GC9A01A_TEON 0x35       ///< Tearing Effect Line ON
#define GC9A01A_MADCTL 0x36     ///< Memory Access Control
#define GC9A01A_VSCRSADD 0x37   ///< Vertical Scrolling Start Address
#define GC9A01A_IDLEOFF 0x38    ///< Idle mode OFF
#define GC9A01A_IDLEON 0x39     ///< Idle mode ON
#define GC9A01A_COLMOD 0x3A     ///< Pixel Format Set
#define GC9A01A_CONTINUE 0x3C   ///< Write Memory Continue
#define GC9A01A_TEARSET 0x44    ///< Set Tear Scanline
#define GC9A01A_GETLINE 0x45    ///< Get Scanline
#define GC9A01A_SETBRIGHT 0x51  ///< Write Display Brightness
#define GC9A01A_SETCTRL 0x53    ///< Write CTRL Display
#define GC9A01A1_POWER7 0xA7    ///< Power Control 7
#define GC9A01A_TEWC 0xBA       ///< Tearing effect width control
#define GC9A01A1_POWER1 0xC1    ///< Power Control 1
#define GC9A01A1_POWER2 0xC3    ///< Power Control 2
#define GC9A01A1_POWER3 0xC4    ///< Power Control 3
#define GC9A01A1_POWER4 0xC9    ///< Power Control 4
#define GC9A01A_RDID1 0xDA      ///< Read ID 1
#define GC9A01A_RDID2 0xDB      ///< Read ID 2
#define GC9A01A_RDID3 0xDC      ///< Read ID 3
#define GC9A01A_FRAMERATE 0xE8  ///< Frame rate control
#define GC9A01A_SPI2DATA 0xE9   ///< SPI 2DATA control
#define GC9A01A_INREGEN2 0xEF   ///< Inter register enable 2
#define GC9A01A_GAMMA1 0xF0     ///< Set gamma 1
#define GC9A01A_GAMMA2 0xF1     ///< Set gamma 2
#define GC9A01A_GAMMA3 0xF2     ///< Set gamma 3
#define GC9A01A_GAMMA4 0xF3     ///< Set gamma 4
#define GC9A01A_IFACE 0xF6      ///< Interface control
#define GC9A01A_INREGEN1 0xFE   ///< Inter register enable 1

// Color definitions
#define GC9A01A_BLACK 0x0000        ///<   0,   0,   0
#define GC9A01A_NAVY 0x000F         ///<   0,   0, 123
#define GC9A01A_DARKGREEN 0x03E0    ///<   0, 125,   0
#define GC9A01A_DARKCYAN 0x03EF     ///<   0, 125, 123
#define GC9A01A_MAROON 0x7800       ///< 123,   0,   0
#define GC9A01A_PURPLE 0x780F       ///< 123,   0, 123
#define GC9A01A_OLIVE 0x7BE0        ///< 123, 125,   0
#define GC9A01A_LIGHTGREY 0xC618    ///< 198, 195, 198
#define GC9A01A_DARKGREY 0x7BEF     ///< 123, 125, 123
#define GC9A01A_BLUE 0x001F         ///<   0,   0, 255
#define GC9A01A_GREEN 0x07E0        ///<   0, 255,   0
#define GC9A01A_CYAN 0x07FF         ///<   0, 255, 255
#define GC9A01A_RED 0xF800          ///< 255,   0,   0
#define GC9A01A_MAGENTA 0xF81F      ///< 255,   0, 255
#define GC9A01A_YELLOW 0xFFE0       ///< 255, 255,   0
#define GC9A01A_WHITE 0xFFFF        ///< 255, 255, 255
#define GC9A01A_ORANGE 0xFD20       ///< 255, 165,   0
#define GC9A01A_GREENYELLOW 0xAFE5  ///< 173, 255,  41
#define GC9A01A_PINK 0xFC18         ///< 255, 130, 198

#define MADCTL_MY 0x80   ///< Bottom to top
#define MADCTL_MX 0x40   ///< Right to left
#define MADCTL_MV 0x20   ///< Reverse Mode
#define MADCTL_ML 0x10   ///< LCD refresh Bottom to top
#define MADCTL_RGB 0x00  ///< Red-Green-Blue pixel order
#define MADCTL_BGR 0x08  ///< Blue-Green-Red pixel order
#define MADCTL_MH 0x04   ///< LCD refresh right to left

#define SEQ_ARGS_MASK 0x7F
#define SEQ_WAIT_MASK 0x80

// Sequence init extracted from internet, not sure what this seq means.
static const uint8_t screen_init_seq[] = {
    GC9A01A_INREGEN2, 0,  //
    0xEB, 1, 0x14,        // ?
    GC9A01A_INREGEN1, 0,  //
    GC9A01A_INREGEN2, 0,  //
    0xEB, 1, 0x14,        // ?
    0x84, 1, 0x40,        // ?
    0x85, 1, 0xFF,        // ?
    0x86, 1, 0xFF,        // ?
    0x87, 1, 0xFF,        // ?
    0x88, 1, 0x0A,        // ?
    0x89, 1, 0x21,        // ?
    0x8A, 1, 0x00,        // ?
    0x8B, 1, 0x80,        // ?
    0x8C, 1, 0x01,        // ?
    0x8D, 1, 0x01,        // ?
    0x8E, 1, 0xFF,        // ?
    0x8F, 1, 0xFF,        // ?
    0xB6, 2, 0x00, 0x00,  // ?
    GC9A01A_MADCTL, 1, MADCTL_MX | MADCTL_BGR, GC9A01A_COLMOD, 1, 0x05, 0x90, 4,
    0x08, 0x08, 0x08, 0x08,     // ?
    0xBD, 1, 0x06,              // ?
    0xBC, 1, 0x00,              // ?
    0xFF, 3, 0x60, 0x01, 0x04,  // ?
    GC9A01A1_POWER2, 1, 0x13, GC9A01A1_POWER3, 1, 0x13, GC9A01A1_POWER4, 1,
    0x22, 0xBE, 1, 0x11,        // ?
    0xE1, 2, 0x10, 0x0E,        // ?
    0xDF, 3, 0x21, 0x0c, 0x02,  // ?
    GC9A01A_GAMMA1, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A, GC9A01A_GAMMA2, 6,
    0x43, 0x70, 0x72, 0x36, 0x37, 0x6F, GC9A01A_GAMMA3, 6, 0x45, 0x09, 0x08,
    0x08, 0x26, 0x2A, GC9A01A_GAMMA4, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
    0xED, 2, 0x1B, 0x0B,  // ?
    0xAE, 1, 0x77,        // ?
    0xCD, 1, 0x63,        // ?
    // Unsure what this line (from manufacturer's boilerplate code) is
    // meant to do, but users reported issues, seems to work OK without:
    // 0x70, 9, 0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03, // ?
    GC9A01A_FRAMERATE, 1, 0x34, 0x62, 12, 0x18, 0x0D, 0x71, 0xED, 0x70,
    0x70,  // ?
    0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70, 0x63, 12, 0x18, 0x11, 0x71, 0xF1, 0x70,
    0x70,  // ?
    0x18, 0x13, 0x71, 0xF3, 0x70, 0x70, 0x64, 7, 0x28, 0x29, 0xF1, 0x01, 0xF1,
    0x00, 0x07,                                                            // ?
    0x66, 10, 0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00,  // ?
    0x67, 10, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98,  // ?
    0x74, 7, 0x10, 0x85, 0x80, 0x00, 0x00, 0x4E, 0x00,                     // ?
    0x98, 2, 0x3e, 0x07,                                                   // ?
    GC9A01A_TEON, 0, GC9A01A_INVON, 0, GC9A01A_SLPOUT, 0x80,  // Exit sleep
    GC9A01A_DISPON, 0x80,                                     // Display on
    0x00                                                      // End of list
};

static void IRAM_ATTR
__handle_data_command_pre_transmision(spi_transaction_t* trans) {
  int dc = (int)trans->user;
  gpio_set_level(SCREEN_PIN_DC, dc);
}

static const char* TAG = "main";
static spi_host_device_t spi_bus = SPI2_HOST;
static spi_device_handle_t screen_dev_h;
static const uint32_t screen_buffer_len = 240 * 240 * sizeof(uint16_t);
static uint8_t* screen_buffer;

static const spi_bus_config_t buscfg = {.miso_io_num = SPI_BUS_PIN_MISO,
                                        .mosi_io_num = SPI_BUS_PIN_MOSI,
                                        .sclk_io_num = SPI_BUS_PIN_CLK,
                                        .quadwp_io_num = -1,
                                        .quadhd_io_num = -1,
                                        .max_transfer_sz = 131072};

static const spi_device_interface_config_t devcfg = {
    .clock_speed_hz = mhz(40),
    .mode = 0,
    .spics_io_num = SPI_BUS_PIN_CS,
    .queue_size = 7,
    .pre_cb = __handle_data_command_pre_transmision,
};

#define SPI_DATA 1
#define SPI_COMMAND 0

static void spi_send_byte(const uint8_t data, const uint8_t data_command) {
  esp_err_t error;
  spi_transaction_t t;

  memset(&t, 0, sizeof(t));
  t.length = 8;
  t.tx_buffer = &data;
  t.user = (void*)(size_t)data_command;
  error = spi_device_polling_transmit(screen_dev_h, &t);
  assert(error == ESP_OK);
}

static void spi_send_word(const uint16_t data, const uint8_t data_command) {
  esp_err_t error;
  spi_transaction_t t;

  memset(&t, 0, sizeof(t));
  const uint16_t _lsb_data = (data >> 8) | (data << 8);
  t.length = 16;
  t.tx_buffer = &_lsb_data;
  t.user = (void*)(size_t)data_command;
  error = spi_device_polling_transmit(screen_dev_h, &t);
  assert(error == ESP_OK);
}

static void spi_send_pixels(const uint8_t* data, const uint32_t data_length) {
  esp_err_t error;
  spi_transaction_t t;

  memset(&t, 0, sizeof(t));
  t.length = 8 * data_length;
  t.tx_buffer = &data;
  t.user = (void*)(size_t)1;
  error = spi_device_polling_transmit(screen_dev_h, &t);
  assert(error == ESP_OK);
}

static void fill_color(uint16_t color) {
  memset(screen_buffer, 0x00, screen_buffer_len);
  uint16_t* b = (uint16_t*)screen_buffer;

  for (uint8_t x = 0; x < 240; x++) {
    for (uint8_t y = 0; y < 240; y++) {
      b[(x * 240) + y] = (color >> 8) | (color << 8);
    }
  }
}

static void render_buffer() {
  spi_device_acquire_bus(screen_dev_h, portMAX_DELAY);
  spi_send_byte(GC9A01A_CASET, SPI_COMMAND);
  spi_send_word(0, SPI_DATA);
  spi_send_word(239, SPI_DATA);
  spi_send_byte(GC9A01A_RASET, SPI_COMMAND);
  spi_send_word(0, SPI_DATA);
  spi_send_word(239, SPI_DATA);
  spi_send_byte(GC9A01A_RAMWR, SPI_COMMAND);
  spi_send_pixels(screen_buffer, screen_buffer_len);
  spi_device_release_bus(screen_dev_h);
}

void render_with_timing(uint16_t color) {
  uint32_t start = esp_timer_get_time() / 1000ULL;
  fill_color(color);
  render_buffer();
  uint32_t end = esp_timer_get_time() / 1000ULL;
  ESP_LOGI(TAG, "fgt = %dms", end - start);
}

void app_main() {
  esp_task_wdt_deinit();
  screen_buffer = spi_bus_dma_memory_alloc(
      SPI2_HOST, screen_buffer_len + (screen_buffer_len / 4), 0);
  if (!screen_buffer) {
    ESP_LOGE(TAG, "Error no enough memory for screen_buffer");
    while (1) {
    }
  }

  gpio_config_t pin;
  pin.intr_type = GPIO_INTR_DISABLE;
  pin.mode = GPIO_MODE_OUTPUT;
  pin.pull_up_en = 1;
  pin.pin_bit_mask = 1 << SCREEN_PIN_DC;
  gpio_config(&pin);

  esp_err_t ret;
  ESP_LOGI(TAG, "Initializing SPI Bus");
  ret = spi_bus_initialize(spi_bus, &buscfg, SPI_DMA_CH_AUTO);
  ESP_ERROR_CHECK(ret);

  ESP_LOGI(TAG, "Initializing SPI Device");
  ret = spi_bus_add_device(spi_bus, &devcfg, &screen_dev_h);
  ESP_ERROR_CHECK(ret);

  ESP_LOGI(TAG, "Initializing screen sequence");
  spi_send_byte(GC9A01A_SWRESET, SPI_COMMAND);
  sleep_ms(150);

  const uint8_t* init_cmds = (uint8_t*)screen_init_seq;
  // Go through the sequence table
  while (*init_cmds != 0x00) {
    // Send command.
    spi_device_acquire_bus(screen_dev_h, portMAX_DELAY);
    spi_send_byte(*init_cmds, SPI_COMMAND);
    init_cmds++;
    // Check next byte for num of arguments
    uint8_t num_args = *init_cmds & SEQ_ARGS_MASK;
    uint8_t should_wait = *init_cmds & SEQ_WAIT_MASK;
    init_cmds++;

    for (uint8_t arg = 0; arg < num_args; arg++) {
      spi_send_byte(*init_cmds, SPI_DATA);
      init_cmds++;
    }

    spi_device_release_bus(screen_dev_h);
    if (should_wait) {
      sleep_ms(150);
    }
  }
  ESP_LOGI(TAG, "done!");

  while (1) {
    for (uint16_t h = 0; h < 360; h ++) {
      color_hsv_t hsv = {
        .h = h, .s = 1, .v = 1,
      };
      color_rgb_16bits_t bits = rgb_to_16bit(hsv_to_rgb(hsv));
      uint16_t color_bits = *((uint16_t*)&bits);
      render_with_timing(color_bits);
      sleep_ms(30);
    }
  }

  free(screen_buffer);
}
