// Set serial for debug console (to the Serial Monitor, default speed 115200)
#define SerialMon Serial
// Set serial for AT commands (to the module)
#define SerialAT Serial1
#define TINY_GSM_MODEM_SIM800    // Modem is SIM800
#define TINY_GSM_RX_BUFFER 1024  // Set RX buffer to 1Kb
// Set phone numbers, if you want to test SMS and Calls
#define CALL_TARGET "+36305787532"



#include "utilities.h"
#include <TinyGsmClient.h>
#include "driver/rtc_io.h"
#include <StreamDebugger.h>

RTC_DATA_ATTR StreamDebugger debugger(SerialAT, SerialMon);
RTC_DATA_ATTR TinyGsm modem(debugger);
RTC_DATA_ATTR int initialized = 0;

void setup() {
  SerialMon.begin(115200);
  SerialAT.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);
  rtc_gpio_deinit(GPIO_NUM_27);
  delay(10);

  SerialMon.printf("Init value: %d\n", initialized);
  if (initialized == 0) {
    initSystem();
  } else {
    initWakeUpSetup();
    setupPMU();
    showBatteryStatus();
    setupModem();
    modem.setPhoneFunctionality(1, false);
    modem.sendAT("+CNETLIGHT=0");
    delay(100);
    call();
  }

  deepSleepWakeUpConfig();
  SerialMon.println("Going to sleep now");
  modem.setPhoneFunctionality(0, false);
  delay(100);
  esp_deep_sleep_start();

}


void loop() {

}



void deepSleepWakeUpConfig() {
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_27, 0);
  rtc_gpio_pullup_en(GPIO_NUM_27);
  rtc_gpio_pulldown_dis(GPIO_NUM_27);
}

void initWakeUpSetup() {
  SerialMon.println("Init wake up setup");
  setCpuFrequencyMhz(10);
  pinMode(13, OUTPUT);  //battery status led
}

void call() {
  SerialMon.print("Calling:");
  SerialMon.println(CALL_TARGET);

  bool res = modem.callNumber(CALL_TARGET);

  SerialMon.print("Call:");
  SerialMon.println(res ? "OK" : "fail");
  // Hang up after 10 seconds
  delay(15000);
}

void blink(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(13, HIGH);  // turn the LED on (HIGH is the voltage level)
    delay(250);              // wait for a second
    digitalWrite(13, LOW);   // turn the LED off by making the voltage LOW
    delay(250);
  }
}

void showBatteryStatus() {
  int leds = IP5306_LEDS2PCT(IP5306_GetLevelLeds());
  SerialMon.printf("%d%%\n", leds);
  switch (leds) {
    case 0 ... 24: blink(1); break;
    case 25 ... 49: blink(2); break;
    case 50 ... 74: blink(3); break;
    case 75 ... 100: blink(4); break;
  }
}


void initSystem() {


  initWakeUpSetup();

  // Start power management
  if (setupPMU() == false) {
    SerialMon.println("Setting power error");
  }

  // Some start operations
  setupModem();
  delay(2000);

  // Restart takes quite some time
  // To skip it, call init() instead of restart()
  SerialMon.println("Initializing modem...");
  modem.init();

  // Swap the audio channels
  SerialAT.print("AT+CHFA=1\r\n");
  delay(2);

  // Calling line identification presentation
  SerialAT.print("AT+CLIP=1\r\n");
  delay(4000);
  modem.sendAT("+CNETLIGHT=0");
  digitalWrite(13, HIGH);  // turn the LED on (HIGH is the voltage level)
  delay(1000);             // wait for a second
  digitalWrite(13, LOW);   // turn the LED off by making the voltage LOW
  SerialMon.println("Init done");
  initialized = 1;
}
