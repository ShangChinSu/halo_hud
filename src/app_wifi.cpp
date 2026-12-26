#include "app_wifi.h"


namespace wifi
{

namespace
{
volatile uint8_t g_last_disconnect_reason = 0;
int8_t g_scanned_rssi = 0;
int g_scanned_auth = -1;
bool g_scan_done = false;

void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info)
{
	if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED)
	{
		g_last_disconnect_reason = info.wifi_sta_disconnected.reason;
		Serial.printf("\n[WiFi] Disconnected (reason=%u: %s)\n",
					  g_last_disconnect_reason,
					  WiFi.disconnectReasonName(static_cast<wifi_err_reason_t>(g_last_disconnect_reason)));
	}
	else if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP)
	{
		g_last_disconnect_reason = 0;
	}
}

void scanForTargetAp()
{
	g_scanned_rssi = 0;
	g_scanned_auth = -1;
	int n = WiFi.scanNetworks(false, true);
	g_scan_done = true;

	Serial.printf("[WiFi] Scan found %d 2.4GHz network(s):\n", n);
	for (int i = 0; i < n; ++i)
	{
		String found_ssid = WiFi.SSID(i);
		int32_t rssi = WiFi.RSSI(i);
		int auth = static_cast<int>(WiFi.encryptionType(i));
		Serial.printf("  - %s (%ld dBm, auth=%d)\n", found_ssid.c_str(), static_cast<long>(rssi), auth);
		if (found_ssid == SSID)
		{
			g_scanned_rssi = static_cast<int8_t>(rssi);
			g_scanned_auth = auth;
		}
	}
	WiFi.scanDelete();
}
} // namespace


uint8_t lastDisconnectReason()
{
	return g_last_disconnect_reason;
}


int8_t scannedRssi()
{
	return g_scan_done ? g_scanned_rssi : 1; // 1 means not scanned yet
}


int scannedAuthMode()
{
	return g_scanned_auth;
}


void retryConnect()
{
	if (WiFi.status() == WL_CONNECTED)
	{
		return;
	}
	Serial.println("[WiFi] Retrying connection...");
	WiFi.begin(SSID, PASSWORD);
}


void initialization()
{
	static bool event_registered = false;
	if (!event_registered)
	{
		WiFi.onEvent(onWiFiEvent);
		event_registered = true;
	}

	g_last_disconnect_reason = 0;
	g_scan_done = false;

	WiFi.persistent(false);
	WiFi.mode(WIFI_STA);
	// Balanced TX power: avoids 19.5dBm RF brownout on ESP32-C3 while preserving range
	WiFi.setTxPower(WIFI_POWER_11dBm);
	WiFi.setSleep(false);
	WiFi.setMinSecurity(WIFI_AUTH_WPA_PSK);
	WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
	WiFi.setAutoReconnect(true);
	WiFi.begin(SSID, PASSWORD);

	Serial.print("[WiFi] Connecting to ");
	Serial.print(SSID);

	uint32_t start = millis();
	// Wait up to 8 seconds for connection, then continue offline
	while (WiFi.status() != WL_CONNECTED && (millis() - start < 8000))
	{
		delay(250);
		Serial.print(".");
	}

	if (WiFi.status() == WL_CONNECTED)
	{
		Serial.println("\n[WiFi] Connected! IP: " + WiFi.localIP().toString());
	}
	else
	{
		Serial.printf("\n[WiFi] Connect timeout (status=%d, reason=%u). Scanning 2.4GHz...\n",
					  static_cast<int>(WiFi.status()), g_last_disconnect_reason);
		scanForTargetAp();
		WiFi.begin(SSID, PASSWORD);
	}
}


} // namespace wifi
