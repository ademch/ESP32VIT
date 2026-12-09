#include <WiFi.h>

#include <Wire.h>
#include "SPIFFS.h"
#include "pinsConfig.h"
#include "DS3231.h"
#include "ADS1115.h"
#include "vit.h"

// https://github.com/espressif/arduino-esp32/blob/master/libraries/SD/examples/SD_Test/SD_Test.ino
#include <SD.h>
#include <SPI.h>

const char* strBuildTimestamp = __TIMESTAMP__;

// Enter your WiFi credentials
const char *ssid        = "mzorova";
const char *password    =
#include "password.d"
;

const char *ap_ssid     = "ESP32VIT_AP";
const char *ap_password = "12345678";

PANGEKSAVITStatus pangeksavitStatus;

SemaphoreHandle_t vitMutex = nullptr;
SemaphoreHandle_t sdcardMutex = nullptr;

void startControlServer();

// Callback when station connects
void onClientConnected(WiFiEvent_t event, WiFiEventInfo_t info)
{
	Serial.println(">> New client connected!");
	Serial.print("MAC: ");
	for (int i = 0; i < 6; i++) {
		Serial.printf("%02X", info.wifi_ap_staconnected.mac[i]);
		if (i < 5) Serial.print(":");
	}
	Serial.println();
}

// Callback when station disconnects
void onClientDisconnected(WiFiEvent_t event, WiFiEventInfo_t info)
{
	Serial.println(">> Client disconnected!");
	Serial.print("MAC: ");
	for (int i = 0; i < 6; i++) {
		Serial.printf("%02X", info.wifi_ap_stadisconnected.mac[i]);
		if (i < 5) Serial.print(":");
	}
	Serial.println();
}

bool i2cDevicePresent(uint8_t address)
{
	Wire.beginTransmission(address);
	return Wire.endTransmission() == 0;
}

//void SetGPIOStateLowHiZ(uint8_t pin, uint16_t state)
//{
	//if (state == LOW)
	//{
	//	digitalWrite(pin, LOW);
	//	pinMode(pin, OUTPUT);
	//}
	//else if (state == HIGH_Z)
	//{
	//	// Hi-Z
	//	pinMode(pin, INPUT);
	//}
//}

// DEBUG!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! TODO: Switch back
void SetGPIOStateLowHiZ(uint8_t pin, uint16_t state)
{
	if (state == LOW)
	{
		digitalWrite(pin, HIGH);
		pinMode(pin, OUTPUT);
	}
	else if (state == HIGH_Z)
	{
		// Hi-Z
		digitalWrite(pin, LOW);
		pinMode(pin, OUTPUT);
	}
}


void SetVITGain(VIT_GAIN gain)
{
    if (gain > VIT_GAIN_X0_0001) return;

    for (uint8_t i = 0; i < 4; i++)
    {
        SetGPIOStateLowHiZ(RELAY_PINS[i], RELAY_STATES[gain][i]);
    }

	pangeksavitStatus.vit_gain = gain;
	Serial.printf("Setting VIT gain to: %d\n", pangeksavitStatus.vit_gain);
}


void setup()
{
	delay(2000);

	// Start UART
	Serial.begin(115200);
  
	// Enable diagnostic output for WiFi libraries
	Serial.setDebugOutput(true);

	// configure LED pins
	digitalWrite(LED_AMBER_GPIO_NUM, LOW);
	pinMode(LED_AMBER_GPIO_NUM, OUTPUT);

	digitalWrite(LED_GREEN_GPIO_NUM, LOW);
	pinMode(LED_GREEN_GPIO_NUM, OUTPUT);

	// configure RELAY CONTROL pins
	SetVITGain(VIT_GAIN_X0);

	// Initialize I2C with custom pins and frequency (default 100kHz)
	Wire.begin(I2C_SDA_GPIO_NUM, I2C_SCL_GPIO_NUM, 100000);	// SDA, SCL, frequency in Hz

	Serial.print("Connecting to DS3231 RTC...");

		DS3231& rtc = DS3231::getInstance();
		if (!i2cDevicePresent(I2C_RTC_ADDRESS))
		{
			digitalWrite(LED_AMBER_GPIO_NUM, HIGH);
			Serial.println("fail");
		}
		else
		{
			Serial.println("success");

			rtc.bOnline = true;

			if (!rtc.oscillatorCheck())
				Serial.println("RTC oscillator was stopped, check battery");
			else
			{
				rtc.bTimeIsGood = true;

				Serial.println("RTC oscillator runs, battery OK");
			}

		}

	Serial.print("Connecting to ADS1115...");

		ADS1115& adc = ADS1115::getInstance();
		if (!i2cDevicePresent(I2C_ADS_ADDRESS))
		{
			digitalWrite(LED_AMBER_GPIO_NUM, HIGH);
			Serial.println("fail");
		}
		else
		{
			Serial.println("success");

			adc.bOnline = true;

			adc.begin();

			adc.setGain(ADS1115::Gain::GAIN_SIXTEEN);           // +/-0.256 V
			adc.setDataRate(ADS1115::DataRate::SPS_32);
		}

	Serial.print("Initializing SD card...");

		if (!SD.begin(SS, SPI, 1000000))	// CS_PIN, HARDWARE INTERFACE, SPEED
		{
			digitalWrite(LED_AMBER_GPIO_NUM, HIGH);
			Serial.println("fail");
		}
		else
		{
			Serial.println("success");

			pangeksavitStatus.bSDcardPresent = true;

			Serial.printf("Total space: %llu MB\n", SD.totalBytes() / (1024UL * 1024UL));
			Serial.printf("Used space: %llu MB\n",  SD.usedBytes()  / (1024UL * 1024UL));
		}


	if (true)
	{
		WiFi.softAP(ap_ssid, ap_password);
		Serial.print("WiFi AP started: ");
		Serial.println(ap_ssid);
		Serial.print("IP address: ");
		Serial.println(WiFi.softAPIP());

		// Register callback for AP client connection/disconnection
		WiFi.onEvent(onClientConnected,    ARDUINO_EVENT_WIFI_AP_STACONNECTED);
		WiFi.onEvent(onClientDisconnected, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);
	}
	else // Station mode (connect to a router)
	{
		WiFi.begin(ssid, password);
		WiFi.setSleep(false);
				
		Serial.print("Connecting to WiFi access point ");
		Serial.print(ssid);
		while (WiFi.status() != WL_CONNECTED)
		{
			delay(250);			// wait for connection
			Serial.print(".");
		}
		Serial.println("success");
	}

	Serial.print("Mounting SPIFFS...");

		// Mount SPIFFS
		if (!SPIFFS.begin(true)) { // true = format if failed
			Serial.println("Failed to mount SPIFFS");
			return;
		}

	Serial.println("SPIFFS mounted successfully");

	// Get total and used bytes
	Serial.printf("* SPIFFS partition: %u kbytes\n", SPIFFS.totalBytes() >> 10);
	Serial.printf("* SPIFFS used: %u kbytes\n",      SPIFFS.usedBytes()  >> 10);


	Serial.println("Launching http servers...");

		vitMutex    = xSemaphoreCreateMutex();
		sdcardMutex = xSemaphoreCreateMutex();

		startControlServer();

	Serial.println("success");

	Serial.print("All ready! Use 'http://");
	Serial.print(WiFi.localIP());
	Serial.println("' to connect");

	digitalWrite(LED_GREEN_GPIO_NUM, HIGH);
}



void loop()
{
	DS3231& rtc  = DS3231::getInstance();
	ADS1115& adc = ADS1115::getInstance();

	PANGEKSAVITStatus statusSnapshot;
	bool bSnapshotValid = false;

	xSemaphoreTake(vitMutex, portMAX_DELAY);

		if (pangeksavitStatus.bMonitoringInProgress)
		{

			pangeksavitStatus.strRTCdateTime = rtc.GetTime();
			Serial.printf("Date time: %s\n", pangeksavitStatus.strRTCdateTime.c_str());

			pangeksavitStatus.fRTCtemperature = rtc.getTemperature();
			Serial.printf("Temperature: %f\n", pangeksavitStatus.fRTCtemperature);

			pangeksavitStatus.fADCVoltage = adc.readVoltageDifferential(ADS1115_AIN0, ADS1115_AIN1);
			Serial.printf("ADC voltage: %f\n", pangeksavitStatus.fADCVoltage);

			// I = (Uadc * vit_gain)/R
			pangeksavitStatus.fVITcurrent = (pangeksavitStatus.fADCVoltage /** vit_gainC[pangeksavitStatus.vit_gain]*/) / 100.0;
			Serial.printf("VIT gain: %d\n", pangeksavitStatus.vit_gain);
			Serial.printf("VIT current: %f\n", pangeksavitStatus.fVITcurrent);

			// P = Cgas * I
			pangeksavitStatus.fVITpressureTorr = CalculatePressureTorr( pangeksavitStatus.fVITcurrent, pangeksavitStatus.gasIdx );
			Serial.printf("VIT pressureTorr: %f\n", pangeksavitStatus.fVITpressureTorr);


			// save snapshot to be able to release mutex asap and save to sdcard later
			statusSnapshot = pangeksavitStatus;
			//bSnapshotValid = true;

			// ================= Analyze voltage range to select the right vit gain ====================
			if (pangeksavitStatus.fADCVoltage >= UPPER_THRESHOLD_MV)
			{
				// Approaching the upper measurement limit: decrease gain coefficient
				if (pangeksavitStatus.vit_gain < VIT_GAIN_X0_0001)
				{
					pangeksavitStatus.vit_gain = static_cast<VIT_GAIN>(pangeksavitStatus.vit_gain + 1);
					SetVITGain(pangeksavitStatus.vit_gain);
				}
			}
			else if (pangeksavitStatus.fADCVoltage <= LOWER_THRESHOLD_MV)
			{
				// Signal is close to zero: increase gain coefficient
				if (pangeksavitStatus.vit_gain > VIT_GAIN_X1)
				{
					pangeksavitStatus.vit_gain = static_cast<VIT_GAIN>(pangeksavitStatus.vit_gain - 1);
					SetVITGain(pangeksavitStatus.vit_gain);
				}
			}
			// ==========================================================================================

		}

	xSemaphoreGive(vitMutex);

	// Save reading to SDcard
	if (pangeksavitStatus.bSDcardPresent && bSnapshotValid)
	{
		char buffer[128];
		snprintf(buffer, sizeof(buffer), "%s\t%.2f\t%.4f\n",
										  statusSnapshot.strRTCdateTime.c_str(),
										  statusSnapshot.fRTCtemperature,
										  statusSnapshot.fADCVoltage);

		xSemaphoreTake(sdcardMutex, portMAX_DELAY);

			File logFile = SD.open("/VIT_log.txt", FILE_APPEND);
			if (logFile)
			{
				logFile.print(buffer);
				logFile.close();
			}

		xSemaphoreGive(sdcardMutex);
	}

	delay(2000);

}
