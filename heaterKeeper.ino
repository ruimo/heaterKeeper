// -*- mode: c++ -*-

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "driver/spi_master.h"
#include "soc/gpio_struct.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "soc/uart_struct.h"
#include <math.h>
#include "BLEDevice.h"
#include <HardwareSerial.h>
#include "esp_dsp.h"
#include "pattern_finder.h"

#error "secrets.h.sampleをベースに自分用のsecrets.hを作成し、この#error行は削除してください。"
#include "secrets.h"

#define SAMPLING_FREQUENCY 10000
unsigned int sampling_period_us = 1000L * 1000L / SAMPLING_FREQUENCY;

#define N_SAMPLES 1024
int N = N_SAMPLES;
// Input test array
__attribute__((aligned(16)))
float x1[N_SAMPLES];
// Window coefficients
__attribute__((aligned(16)))
float wind[N_SAMPLES];
// working complex array
__attribute__((aligned(16)))
float y_cf[N_SAMPLES * 2];

// SwitchBot のユーザ定義サービス
static BLEUUID serviceUUID("cba20d00-224d-11e6-9fb8-0002a5d5c51b");
// 上記サービス内の対象キャラクタリスティック
static BLEUUID    charUUID("cba20002-224d-11e6-9fb8-0002a5d5c51b");
// SwitchBot の Press コマンド
static uint8_t cmdPress[3] = {0x57, 0x01, 0x00};

static BLEAdvertisedDevice* myDevice = nullptr;

class AdvCallback: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    Serial.println("BLE device found: ");
    String addr = advertisedDevice.getAddress().toString().c_str();
    Serial.printf("addr=[%s]\r\n", addr.c_str());
    if (addr.equalsIgnoreCase(addrSwitchBot)) {
      // SwitchBot を発見
      Serial.println("found SwitchBot");
      advertisedDevice.getScan()->stop();
      myDevice = new BLEAdvertisedDevice(advertisedDevice);
    }
  }
};

void setup() {
  pinMode(32, ANALOG);
  Serial.begin(115200);
  BLEDevice::init("");
  // デバイスからのアドバタイズをスキャン
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new AdvCallback());
  pBLEScan->setActiveScan(true);
  pBLEScan->start(30); 
}

PatternFinder pf;
void loop() {
  esp_err_t ret = dsps_fft2r_init_fc32(NULL, CONFIG_DSP_MAX_FFT_SIZE);
  if (ret != ESP_OK) {
    Serial.printf("Not possible to initialize FFT. Error = %i", ret);
    return;
  }

  dsps_wind_hann_f32(wind, N); // Generate hann window
  //  dsps_tone_gen_f32(x1, N, 1.0, 0.16, 0); // Generate input signal: A=1.0, F=0.16

  float ave = 0;
  for (int i = 0; i < N; ++i) {
    unsigned long t = micros();
    int a = analogRead(32);
    while ((micros() - t) < sampling_period_us) ;
    x1[i] = a;
    ave += a;
  }

  ave /= N;
  for (int i = 0; i < N; ++i) {
    x1[i] = x1[i] - ave;
  }

  for (int i = 0 ; i < N ; i++) {
    y_cf[i * 2 + 0] = x1[i] * wind[i];  // 実部
    y_cf[i * 2 + 1] = 0.0;              // 虚部は0
  }

  dsps_fft2r_fc32(y_cf, N); // FFT
  dsps_bit_rev_fc32(y_cf, N); // Bit reverse

  float max = 0.0;
  int maxIdx = -1;
  for (int i = 0 ; i < N / 2 ; i++) {
    float real = y_cf[i * 2 + 0];
    float imag = y_cf[i * 2 + 1];
    float power = (real * real + imag * imag) / N;
    y_cf[i] = 10 * log10f(power);  // dB変換
    if (max < y_cf[i]) {
      max = y_cf[i];
      maxIdx = i;
    }
  }

// Show power spectrum
//  dsps_view(y_cf, N / 2, 64, 10, -60, 40, '|');
  
  Serial.printf("Max: %d\r\n", maxIdx);
  pf.append(maxIdx);
  if (pf.pattern_found()) {
    pf.reset();
    Serial.printf("Push button\r\n");
    if (myDevice != nullptr) {
      if (! connectAndSendCommand()) {
        Serial.println("connectAndSendCommand failed");
      }
    }
  }
  delay(50);
}

// Pressコマンド送信
static bool connectAndSendCommand() {
  Serial.println("start connectAndSendCommand");
  BLEClient* pClient = BLEDevice::createClient();

  bool success = pClient->connect(myDevice);
  if (! success) {
    Serial.println(" - Connect failed.");
    return false;
  }
  Serial.println(" - Connected to server");

  // 対象サービスを得る
  BLERemoteService* pRemoteService = pClient->getService(serviceUUID);
  if (pRemoteService == nullptr) {
    Serial.println("target service not found");
    return false;
  }
  Serial.println("found target service");

  // 対象キャラクタリスティックを得る
  BLERemoteCharacteristic* pRemoteCharacteristic = pRemoteService->getCharacteristic(charUUID);
  if (pRemoteCharacteristic == nullptr) {
    Serial.println("target characteristic not found");
    return false;
  }
  Serial.println("found target characteristic");

  // キャラクタリスティックに Press コマンドを書き込む
  pRemoteCharacteristic->writeValue(cmdPress, sizeof(cmdPress), false);

  delay(3000);
  pClient->disconnect();

  return true;
}
