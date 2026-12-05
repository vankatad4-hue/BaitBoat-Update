#pragma once

// Candidate pin map for the ESP32-DevKitC V4 and integrated Flytec TUSS4470
// shield. Values are documentation/configuration only: the disarmed firmware
// does not configure these pins or communicate with the custom shield.
namespace sonar_pins {
constexpr int VOUT_ADC = 34; // ADC1_CH6; input-only GPIO
constexpr bool VOUT_ADC_AUDIT_SIGNED = false; // Measure signal range/conditioning before enabling.
constexpr int WATER_TEMP_ADC = 35; // ADC1_CH7 candidate; input-only, separate from echo VOUT.
constexpr bool WATER_TEMP_ADC_AUDIT_SIGNED = false; // Verify sensor conductor and conditioning before wiring.
constexpr int IO1 = 25;
constexpr int IO2 = 26;
constexpr int OUT3 = 27;
constexpr int OUT4 = 32;
constexpr int TUSS_CS = 21;
constexpr int SPI_SCK = 18;
constexpr int SPI_MISO = 19;
constexpr int SPI_MOSI = 23;
constexpr bool TUSS_SPI_AUDIT_SIGNED = false; // Keep SPI inactive until board/shield levels are checked.
constexpr int BOAT_UART_TX = 22;
constexpr bool BOAT_UART_TX_AUDIT_SIGNED = false; // Measure coprocessor TX before wiring Boat RX.
constexpr int BOAT_UART_RX = 17; // Candidate Boat-to-Sonar command return.
constexpr bool BOAT_UART_RX_AUDIT_SIGNED = false; // Command UART path remains electrically unsigned.
constexpr int AFE_POWER_ENABLE = 16; // Candidate active-high enable for a default-off TUSS supply switch.
constexpr bool AFE_POWER_ENABLE_AUDIT_SIGNED = false; // Do not drive until switch and pin levels are reviewed.
constexpr int DEEP_SLEEP_WAKE = 33; // RTC GPIO for active-low wake from classic ESP32 deep sleep.
constexpr bool DEEP_SLEEP_WAKE_AUDIT_SIGNED = false; // Boat command/wake line fanout remains unsigned.
constexpr int LIGHT_ENABLE = 4; // Candidate 3.3 V logic output to separate default-off light driver.
constexpr bool LIGHT_ENABLE_AUDIT_SIGNED = false; // No runtime binding; verify board and load first.

// These helpers make the provisional allocation fail at compile time if a
// future pin edit introduces an ESP32 classic input-only or boot-strapping pin
// on a signal that the firmware must drive.
// Test whether a GPIO number is bonded on the classic ESP32's GPIO0..39 range.
constexpr bool isClassicEsp32Gpio(int gpio) { return gpio >= 0 && gpio <= 39; }
// Identify GPIO34..39, which are input-only on the classic ESP32 module.
constexpr bool isInputOnlyClassicEsp32Gpio(int gpio) { return gpio >= 34 && gpio <= 39; }
// Identify GPIO6..11, reserved for the module's SPI flash connection.
constexpr bool isClassicEsp32FlashPin(int gpio) { return gpio >= 6 && gpio <= 11; }
// Report whether a GPIO is RTC-capable and can be used by deep-sleep wake APIs.
constexpr bool isClassicEsp32RtcGpio(int gpio) {
  return gpio == 0 || gpio == 2 || gpio == 4 ||
         (gpio >= 12 && gpio <= 15) ||
         (gpio >= 25 && gpio <= 27) ||
         (gpio >= 32 && gpio <= 39);
}
// Identify boot-strapping pins whose external levels can affect reset startup.
constexpr bool isClassicEsp32StrapPin(int gpio) {
  return gpio == 0 || gpio == 2 || gpio == 5 || gpio == 12 || gpio == 15;
}
}

static_assert(sonar_pins::VOUT_ADC == 34, "VOUT must remain on ADC1 input-only GPIO34");
static_assert(sonar_pins::WATER_TEMP_ADC == 35 &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::WATER_TEMP_ADC) &&
              sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::WATER_TEMP_ADC) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::WATER_TEMP_ADC) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::WATER_TEMP_ADC) &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::VOUT_ADC &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::IO1 &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::IO2 &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::OUT3 &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::OUT4 &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::TUSS_CS &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::SPI_SCK &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::SPI_MISO &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::SPI_MOSI &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::BOAT_UART_TX &&
              sonar_pins::WATER_TEMP_ADC != sonar_pins::BOAT_UART_RX,
              "Temperature ADC candidate must be distinct ADC1 input-only GPIO35");
static_assert(sonar_pins::isClassicEsp32Gpio(sonar_pins::VOUT_ADC) &&
              sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::VOUT_ADC),
              "VOUT must use a classic ESP32 ADC1 input-only GPIO");
static_assert(sonar_pins::isClassicEsp32Gpio(sonar_pins::IO1) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::IO2) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::OUT3) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::OUT4) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::TUSS_CS) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::SPI_SCK) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::SPI_MISO) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::SPI_MOSI) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::BOAT_UART_TX) &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::BOAT_UART_RX),
              "Every provisional sonar signal must use a bonded ESP32 DevKitC GPIO");
static_assert(!sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::IO1) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::IO2) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::TUSS_CS) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::SPI_SCK) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::SPI_MOSI) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::BOAT_UART_TX) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::BOAT_UART_RX),
              "Driven sonar signals cannot use input-only GPIO34..39");
static_assert(!sonar_pins::isClassicEsp32StrapPin(sonar_pins::IO1) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::IO2) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::OUT3) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::OUT4) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::TUSS_CS) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::SPI_SCK) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::SPI_MISO) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::SPI_MOSI) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::BOAT_UART_TX),
              "Avoid classic ESP32 boot-strapping pins in the sonar allocation");
static_assert(!sonar_pins::isClassicEsp32FlashPin(sonar_pins::IO1) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::IO2) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::OUT3) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::OUT4) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::TUSS_CS) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::SPI_SCK) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::SPI_MISO) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::SPI_MOSI) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::BOAT_UART_TX),
              "Avoid classic ESP32 module flash GPIO6..11");
static_assert(sonar_pins::TUSS_CS != sonar_pins::SPI_SCK &&
              sonar_pins::TUSS_CS != sonar_pins::SPI_MISO &&
              sonar_pins::TUSS_CS != sonar_pins::SPI_MOSI,
              "TUSS chip select must be separate from SPI pins");
static_assert(sonar_pins::IO1 != sonar_pins::IO2 &&
              sonar_pins::IO1 != sonar_pins::OUT3 &&
              sonar_pins::IO1 != sonar_pins::OUT4 &&
              sonar_pins::IO1 != sonar_pins::TUSS_CS &&
              sonar_pins::IO1 != sonar_pins::SPI_SCK &&
              sonar_pins::IO1 != sonar_pins::SPI_MISO &&
              sonar_pins::IO1 != sonar_pins::SPI_MOSI &&
              sonar_pins::IO1 != sonar_pins::BOAT_UART_TX &&
              sonar_pins::IO2 != sonar_pins::OUT3 &&
              sonar_pins::IO2 != sonar_pins::OUT4 &&
              sonar_pins::IO2 != sonar_pins::TUSS_CS &&
              sonar_pins::IO2 != sonar_pins::SPI_SCK &&
              sonar_pins::IO2 != sonar_pins::SPI_MISO &&
              sonar_pins::IO2 != sonar_pins::SPI_MOSI &&
              sonar_pins::IO2 != sonar_pins::BOAT_UART_TX &&
              sonar_pins::OUT3 != sonar_pins::OUT4 &&
              sonar_pins::OUT3 != sonar_pins::TUSS_CS &&
              sonar_pins::OUT3 != sonar_pins::SPI_SCK &&
              sonar_pins::OUT3 != sonar_pins::SPI_MISO &&
              sonar_pins::OUT3 != sonar_pins::SPI_MOSI &&
              sonar_pins::OUT3 != sonar_pins::BOAT_UART_TX &&
              sonar_pins::OUT4 != sonar_pins::TUSS_CS &&
              sonar_pins::OUT4 != sonar_pins::SPI_SCK &&
              sonar_pins::OUT4 != sonar_pins::SPI_MISO &&
              sonar_pins::OUT4 != sonar_pins::SPI_MOSI &&
              sonar_pins::OUT4 != sonar_pins::BOAT_UART_TX &&
              sonar_pins::VOUT_ADC != sonar_pins::IO1 &&
              sonar_pins::VOUT_ADC != sonar_pins::IO2 &&
              sonar_pins::VOUT_ADC != sonar_pins::OUT3 &&
              sonar_pins::VOUT_ADC != sonar_pins::OUT4 &&
              sonar_pins::VOUT_ADC != sonar_pins::TUSS_CS &&
              sonar_pins::VOUT_ADC != sonar_pins::SPI_SCK &&
              sonar_pins::VOUT_ADC != sonar_pins::SPI_MISO &&
              sonar_pins::VOUT_ADC != sonar_pins::SPI_MOSI &&
              sonar_pins::VOUT_ADC != sonar_pins::BOAT_UART_TX &&
              sonar_pins::VOUT_ADC != sonar_pins::BOAT_UART_RX &&
              sonar_pins::BOAT_UART_TX != sonar_pins::TUSS_CS &&
              sonar_pins::SPI_SCK != sonar_pins::SPI_MISO &&
              sonar_pins::SPI_SCK != sonar_pins::SPI_MOSI &&
              sonar_pins::SPI_MISO != sonar_pins::SPI_MOSI &&
              sonar_pins::BOAT_UART_TX != sonar_pins::SPI_SCK &&
              sonar_pins::BOAT_UART_TX != sonar_pins::SPI_MISO &&
              sonar_pins::BOAT_UART_TX != sonar_pins::SPI_MOSI,
              "Each sonar signal must own a distinct ESP32 DevKitC GPIO");
static_assert(sonar_pins::BOAT_UART_RX != sonar_pins::BOAT_UART_TX &&
              sonar_pins::BOAT_UART_RX != sonar_pins::IO1 &&
              sonar_pins::BOAT_UART_RX != sonar_pins::IO2 &&
              sonar_pins::BOAT_UART_RX != sonar_pins::OUT3 &&
              sonar_pins::BOAT_UART_RX != sonar_pins::OUT4 &&
              sonar_pins::BOAT_UART_RX != sonar_pins::TUSS_CS &&
              sonar_pins::BOAT_UART_RX != sonar_pins::SPI_SCK &&
              sonar_pins::BOAT_UART_RX != sonar_pins::SPI_MISO &&
              sonar_pins::BOAT_UART_RX != sonar_pins::SPI_MOSI &&
              sonar_pins::BOAT_UART_RX != sonar_pins::VOUT_ADC,
              "Sonar UART RX must be unique in the DevKitC GPIO map");
static_assert(sonar_pins::AFE_POWER_ENABLE == 16 &&
              sonar_pins::isClassicEsp32Gpio(sonar_pins::AFE_POWER_ENABLE) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::AFE_POWER_ENABLE) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::AFE_POWER_ENABLE) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::AFE_POWER_ENABLE),
              "AFE power enable must be an output-capable, non-strap DevKitC GPIO");
static_assert(sonar_pins::DEEP_SLEEP_WAKE == 33 &&
              sonar_pins::isClassicEsp32RtcGpio(sonar_pins::DEEP_SLEEP_WAKE) &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::AFE_POWER_ENABLE &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::IO1 &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::IO2 &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::OUT3 &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::OUT4 &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::TUSS_CS &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::SPI_SCK &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::SPI_MISO &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::SPI_MOSI &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::BOAT_UART_TX &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::BOAT_UART_RX &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::VOUT_ADC &&
              sonar_pins::DEEP_SLEEP_WAKE != sonar_pins::WATER_TEMP_ADC,
              "Deep-sleep wake must use a distinct RTC-capable classic ESP32 input GPIO");
static_assert(!sonar_pins::isClassicEsp32StrapPin(sonar_pins::BOAT_UART_RX) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::BOAT_UART_RX) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::BOAT_UART_RX),
              "Sonar UART RX must be a non-strap, output-capable GPIO");


static_assert(sonar_pins::LIGHT_ENABLE == 4 &&
              sonar_pins::isClassicEsp32RtcGpio(sonar_pins::LIGHT_ENABLE) &&
              !sonar_pins::isInputOnlyClassicEsp32Gpio(sonar_pins::LIGHT_ENABLE) &&
              !sonar_pins::isClassicEsp32FlashPin(sonar_pins::LIGHT_ENABLE) &&
              !sonar_pins::isClassicEsp32StrapPin(sonar_pins::LIGHT_ENABLE) &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::VOUT_ADC &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::WATER_TEMP_ADC &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::IO1 &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::IO2 &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::OUT3 &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::OUT4 &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::TUSS_CS &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::SPI_SCK &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::SPI_MISO &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::SPI_MOSI &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::BOAT_UART_TX &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::BOAT_UART_RX &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::AFE_POWER_ENABLE &&
              sonar_pins::LIGHT_ENABLE != sonar_pins::DEEP_SLEEP_WAKE,
              "Lights candidate must be an unshared output-capable non-strap GPIO");
