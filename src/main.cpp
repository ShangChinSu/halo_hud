#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <WiFi.h>

#include "system_config.h"
#include "display.h"
#include "app_wifi.h"
#include "metrics.h"
#include "events.h"
#include "drivers/TouchDriver.h"
#include "sensors/ImuSensor.h"
#include "ui/ScreenManager.h"
#if HALO_PAGE_DASHBOARD
#include "ui/DashboardScreen.h"
#endif
#if HALO_PAGE_TRIP_STATS
#include "ui/TripStatsScreen.h"
#endif
#if HALO_PAGE_CLOCK
#include "ui/ClockScreen.h"
#endif
#if HALO_PAGE_REST_REMINDER
#include "ui/RestReminderScreen.h"
#endif
#include "ui/LvglDashboard.h"
#if HALO_PAGE_ATTITUDE_INDICATOR
#include "ui/AttitudeIndicatorScreen.h"
#endif
#if HALO_PAGE_GNSS
#include "ui/GnssStatus.h"
#endif
#if HALO_PAGE_IMU_DEBUG
#include "ui/ImuDebugScreen.h"
#endif

#include <math.h>
#include "serial_hil_receiver.h"
#include <lvgl.h>


// * Hardware Display Setup
Arduino_DataBus *bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, TFT_MISO);
Arduino_GFX *gfx = new Arduino_GC9A01(bus, TFT_RST, system_config::displayUpsideDown ? 2 : 0, true);

// * Touch & Sensor Subsystem
TouchDriver touch;
ImuSensor imu;

// * UI Subsystem
ScreenManager screen_manager(gfx);
#if HALO_PAGE_DASHBOARD
DashboardScreen dashboard_screen;
#endif
#if HALO_PAGE_TRIP_STATS
TripStatsScreen trip_stats_screen;
#endif
#if HALO_PAGE_CLOCK
ClockScreen clock_screen;
#endif
#if HALO_PAGE_REST_REMINDER
RestReminderScreen rest_reminder_screen;
#endif
#if HALO_PAGE_ATTITUDE_INDICATOR
AttitudeIndicatorScreen attitude_indicator_screen;
#endif
#if HALO_PAGE_GNSS
GnssStatusScreen gnss_status_screen;
#endif
#if HALO_PAGE_IMU_DEBUG
ImuDebugScreen imu_debug_screen;
#endif

// * Telemetry State
VehicleMetrics vehicle_metrics;
SerialHilReceiver serial_hil_receiver(3000);

// * Timing
uint32_t last_ui_tick = 0;
uint32_t last_wifi_retry_tick = 0;
uint32_t last_lvgl_tick = 0;
bool ntp_synced_on_connect = false;


/**
 * @brief Scans the shared I2C bus (SDA: 4, SCL: 5) to identify all connected chips.
 */
void scanI2CBus()
{
	Serial.println("[I2C] Scanning bus (SDA: 4, SCL: 5)...");
	uint8_t count = 0;

	for (uint8_t addr = 1; addr < 127; ++addr)
	{
		Wire.beginTransmission(addr);
		if (Wire.endTransmission() == 0)
		{
			Serial.printf("[I2C] Found device at 0x%02X", addr);
			if (addr == 0x15) Serial.print(" -> CST816 Touch Controller");
			else if (addr == 0x68) Serial.print(" -> MPU6050 / MPU6500 IMU");
			else if (addr == 0x6B) Serial.print(" -> QMI8658 / LSM6DS IMU");
			else if (addr == 0x76 || addr == 0x77) Serial.print(" -> BMP280 / BME280 Barometer");
			Serial.println();
			count++;
		}
	}

	if (count == 0)
	{
		Serial.println("[I2C] No devices detected.");
	}
	else
	{
		Serial.printf("[I2C] Scan complete. %u device(s) found.\n", count);
	}
}


void setup()
{
	Serial.begin(115200);
	delay(500);
	Serial.println("\n=== Bike Computer Starting ===");

	// 1. Initialize Display Backlight & Controller
	pinMode(TFT_BL, OUTPUT);
	digitalWrite(TFT_BL, HIGH);

	// GC9A01 is normally stable on ESP32 SPI clocks up to the ESP32-C3/APB
	// limit. Set explicitly so GFX's ESP32 40 MHz default is not used.
	if (!gfx->begin(80000000))
	{
		Serial.println("[Display] Initialization failed!");
	}
	else
	{
		Serial.println("[Display] GC9A01 Ready.");
	}

	lvgl_dashboard::init(gfx);

	// 2. Initialize Touch Controller (CST816D)
	if (touch.begin(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT, system_config::displayUpsideDown))
	{
		Serial.println("[Touch] CST816D Ready.");
	}
	else
	{
		Serial.println("[Touch] CST816D not responding or busy.");
	}

	// 3. Scan I2C bus and probe IMU
	scanI2CBus();
	if (imu.begin())
	{
		Serial.printf("[IMU] %s detected & initialized!\n", imu.getTypeName());

		// TODO: Replace these pass-through Ellipsoid Fitting calibration values
		// after IMU calibration. Values are applied in ImuSensor::update()
		// before the attitude-estimation method.
		ImuCalibration calibration = imu.getCalibration();

		// Accelerometer calibration (bias in g, scale matrix dimensionless).
		calibration.accel.bias[0] = 0.0f;
		calibration.accel.bias[1] = 0.0f;
		calibration.accel.bias[2] = 0.0f;
		calibration.accel.scale_mat[0][0] = 1.0f;
		calibration.accel.scale_mat[0][1] = 0.0f;
		calibration.accel.scale_mat[0][2] = 0.0f;
		calibration.accel.scale_mat[1][0] = 0.0f;
		calibration.accel.scale_mat[1][1] = 1.0f;
		calibration.accel.scale_mat[1][2] = 0.0f;
		calibration.accel.scale_mat[2][0] = 0.0f;
		calibration.accel.scale_mat[2][1] = 0.0f;
		calibration.accel.scale_mat[2][2] = 1.0f;

		// Gyroscope calibration (bias in radians/second, scale matrix dimensionless).
		calibration.gyro.bias[0] = 0.0f;
		calibration.gyro.bias[1] = 0.0f;
		calibration.gyro.bias[2] = 0.0f;
		calibration.gyro.scale_mat[0][0] = 1.0f;
		calibration.gyro.scale_mat[0][1] = 0.0f;
		calibration.gyro.scale_mat[0][2] = 0.0f;
		calibration.gyro.scale_mat[1][0] = 0.0f;
		calibration.gyro.scale_mat[1][1] = 1.0f;
		calibration.gyro.scale_mat[1][2] = 0.0f;
		calibration.gyro.scale_mat[2][0] = 0.0f;
		calibration.gyro.scale_mat[2][1] = 0.0f;
		calibration.gyro.scale_mat[2][2] = 1.0f;

		// TODO: Before final release, load the calibrated parameters from NVM
		// and save them after Ellipsoid Fitting calibration completes.
		// Keep the pass-through defaults until valid persisted parameters exist.
		imu.setCalibration(calibration);
	}
	else
	{
		Serial.println("[IMU] No IMU hardware detected on I2C bus.");
	}

	// 4. Register UI Screens
#if HALO_PAGE_DASHBOARD
	screen_manager.addScreen(&dashboard_screen);
#endif
#if HALO_PAGE_TRIP_STATS
	screen_manager.addScreen(&trip_stats_screen);
#endif
#if HALO_PAGE_CLOCK
	screen_manager.addScreen(&clock_screen);
#endif
#if HALO_PAGE_REST_REMINDER
	screen_manager.addScreen(&rest_reminder_screen);
#endif
#if HALO_PAGE_ATTITUDE_INDICATOR
	screen_manager.addScreen(&attitude_indicator_screen);
#endif
#if HALO_PAGE_GNSS
	screen_manager.addScreen(&gnss_status_screen);
#endif
#if HALO_PAGE_IMU_DEBUG
	screen_manager.addScreen(&imu_debug_screen);
#endif
#if HALO_PAGE_TRIP_STATS
	trip_stats_screen.setMetrics(&vehicle_metrics);
	trip_stats_screen.setRideMetrics(&vehicle_metrics.ride);
#endif
#if HALO_PAGE_REST_REMINDER
	rest_reminder_screen.setRideMetrics(&vehicle_metrics.ride);
#endif
	Serial.printf("[UI] %u screens loaded. Ready for swipe gestures.\n", screen_manager.getScreenCount());

	// 5. Connect WiFi & sync time (non-blocking timeout)
	wifi::initialization();
	configTime(system_config::gmtOffset_sec, system_config::daylightOffset_sec, system_config::ntpServer1, system_config::ntpServer2);
	ntp_synced_on_connect = (WiFi.status() == WL_CONNECTED);
}


void loop()
{
	uint32_t now = millis();
	if (now - last_lvgl_tick >= 5)
	{
		last_lvgl_tick = now;
		lv_timer_handler();
	}
	serial_hil_receiver.update();
	bool hil_active = serial_hil_receiver.hasReceivedPacket() && !serial_hil_receiver.isTimedOut();
	bool motion_active = serial_hil_receiver.hasReceivedMotionPacket() && !serial_hil_receiver.isMotionTimedOut();
	const TelemetryState &telemetry = serial_hil_receiver.getTelemetryState();
	uint32_t last_packet_ms = serial_hil_receiver.lastPacketUpdateMs();
	bool heartbeat_active = serial_hil_receiver.hasReceivedPacket() &&
	                        last_packet_ms != 0 &&
	                        (now - last_packet_ms) < serial_hil_receiver.connectionTimeoutMs();
	vehicle_metrics.telemetry_connected = heartbeat_active;
	vehicle_metrics.gnss.telemetry_connected =
	    telemetry.gnss.seq > 0 && !serial_hil_receiver.isGnssTimedOut();
	vehicle_metrics.attitude_telemetry_connected =
	    telemetry.attitude.seq > 0 && !serial_hil_receiver.isAttitudeTimedOut();
	vehicle_metrics.heartbeat_seq = telemetry.motion.seq +
	                                telemetry.attitude.seq +
	                                telemetry.gnss.seq +
	                                telemetry.imu.seq +
	                                telemetry.trip.seq +
	                                telemetry.bike.seq +
	                                telemetry.navigation.seq;
	if (hil_active && telemetry.attitude.seq > 0)
	{
		const float qw = telemetry.attitude.qw;
		const float qx = telemetry.attitude.qx;
		const float qy = telemetry.attitude.qy;
		const float qz = telemetry.attitude.qz;
		vehicle_metrics.roll_deg = atan2f(2.0f * (qw * qx + qy * qz), 1.0f - 2.0f * (qx * qx + qy * qy)) * 180.0f / PI;
		float pitch_sin = 2.0f * (qw * qy - qz * qx);
		pitch_sin = fmaxf(-1.0f, fminf(1.0f, pitch_sin));
		vehicle_metrics.pitch_deg = asinf(pitch_sin) * 180.0f / PI;
		vehicle_metrics.heading_deg = atan2f(2.0f * (qw * qz + qx * qy), 1.0f - 2.0f * (qy * qy + qz * qz)) * 180.0f / PI;
		if (vehicle_metrics.heading_deg < 0.0f)
		{
			vehicle_metrics.heading_deg += 360.0f;
		}
	}
	if (hil_active && telemetry.imu.seq > 0)
	{
		vehicle_metrics.imu.ax_mps2 = telemetry.imu.ax_mps2;
		vehicle_metrics.imu.ay_mps2 = telemetry.imu.ay_mps2;
		vehicle_metrics.imu.az_mps2 = telemetry.imu.az_mps2;
		vehicle_metrics.imu.gx_rps = telemetry.imu.gx_rps;
		vehicle_metrics.imu.gy_rps = telemetry.imu.gy_rps;
		vehicle_metrics.imu.gz_rps = telemetry.imu.gz_rps;
		vehicle_metrics.imu.temp_c = telemetry.imu.temp_c;
		vehicle_metrics.imu.dt_sec = telemetry.imu.dt_sec;
		vehicle_metrics.imu.seq = telemetry.imu.seq;
	}
	if (motion_active && telemetry.motion.seq > 0)
	{
		vehicle_metrics.speed_mps = telemetry.motion.speed_mps;
		vehicle_metrics.altitude_m = telemetry.motion.alt_rel_m;
		vehicle_metrics.has_speed = true;
		if (vehicle_metrics.speed_mps > vehicle_metrics.max_speed_mps)
		{
			vehicle_metrics.max_speed_mps = vehicle_metrics.speed_mps;
		}
		vehicle_metrics.ride.max_speed = vehicle_metrics.max_speed_mps;
	}
	if (hil_active && telemetry.gnss.seq > 0)
	{
		vehicle_metrics.gnss.lat_deg = telemetry.gnss.lat_deg;
		vehicle_metrics.gnss.lon_deg = telemetry.gnss.lon_deg;
		vehicle_metrics.gnss.alt_m = telemetry.gnss.alt_msl_m;
		vehicle_metrics.gnss.satellites = telemetry.gnss.sat_count;
		vehicle_metrics.gnss.fix_type = telemetry.gnss.fix_type;
		if (telemetry.gnss.has_hdop)
		{
			vehicle_metrics.gnss.hdop = telemetry.gnss.hdop;
			vehicle_metrics.gnss.has_hdop = true;
		}
		if (telemetry.gnss.has_heading_deg)
		{
			vehicle_metrics.gnss.heading_deg = telemetry.gnss.heading_deg;
			vehicle_metrics.gnss.has_heading = true;
		}
		if (telemetry.gnss.has_speed_mps)
		{
			vehicle_metrics.gnss.speed_mps = telemetry.gnss.speed_mps;
			vehicle_metrics.gnss.has_speed = true;
		}
	}
	if (hil_active && telemetry.trip.seq > 0)
	{
		vehicle_metrics.avg_speed_mps = telemetry.trip.avg_speed_mps;
		vehicle_metrics.trip_distance_km = telemetry.trip.distance_m / 1000.0f;
		vehicle_metrics.moving_time_sec = telemetry.trip.elapsed_sec;
		vehicle_metrics.has_trip_stats = true;
		vehicle_metrics.ride.avg_speed = telemetry.trip.avg_speed_mps;
		vehicle_metrics.ride.distance = telemetry.trip.distance_m;
		vehicle_metrics.ride.elapsed = telemetry.trip.elapsed_sec;
	}
	if (hil_active && telemetry.bike.seq > 0)
	{
		vehicle_metrics.cadence_rpm = static_cast<uint16_t>(telemetry.bike.cadence_rpm);
		vehicle_metrics.has_cadence = true;
	}
	if (hil_active && telemetry.navigation.seq > 0)
	{
		vehicle_metrics.distance_to_target_m = telemetry.navigation.distance_to_go_m;
		vehicle_metrics.remaining_waypoints = telemetry.navigation.remaining_waypoints;
		vehicle_metrics.has_navigation = true;
	}

	// 1. Poll Touch & Gestures
	if (touch.update())
	{
		TouchGesture gesture = touch.getGesture();
		if (gesture != TouchGesture::NONE)
		{
			Serial.printf("[Touch] Gesture: %s (%d, %d)\n", TouchDriver::gestureToString(gesture), touch.getX(), touch.getY());
			screen_manager.processGesture(gesture, touch.getX(), touch.getY());
		}
	}

	// 2. Background Rest Reminder (auto-switches to Rest Reminder page on alert)
#if HALO_PAGE_REST_REMINDER
	if (rest_reminder_screen.update(vehicle_metrics))
	{
		Serial.println("[RestReminder] Reminder expired! Drink water / take a rest.");
		screen_manager.setScreen(3);
	}
#endif

	// 2. Poll IMU sensor if available (10 Hz update)
	if (imu.isConnected() && !hil_active)
	{
		static uint32_t local_imu_seq = 0;
		imu.update();
		vehicle_metrics.grade_percent = imu.getGradePercent();
		vehicle_metrics.pitch_deg     = imu.getPitchDeg();
		vehicle_metrics.roll_deg      = imu.getRollDeg();
		vehicle_metrics.heading_deg   = imu.getHeadingDeg();
		vehicle_metrics.imu.ax_mps2   = imu.getAccelXMps2();
		vehicle_metrics.imu.ay_mps2   = imu.getAccelYMps2();
		vehicle_metrics.imu.az_mps2   = imu.getAccelZMps2();
		vehicle_metrics.imu.gx_rps    = imu.getGyroXRps();
		vehicle_metrics.imu.gy_rps    = imu.getGyroYRps();
		vehicle_metrics.imu.gz_rps    = imu.getGyroZRps();
		vehicle_metrics.imu.temp_c    = imu.getTemperatureC();
		vehicle_metrics.imu.dt_sec    = imu.getDtSec();
		vehicle_metrics.imu.seq       = ++local_imu_seq;
	}

	// 3. Handle background WiFi retry / SNTP trigger upon connect
	if (WiFi.status() == WL_CONNECTED)
	{
		if (!ntp_synced_on_connect)
		{
			ntp_synced_on_connect = true;
			Serial.println("[WiFi] Connected in background! Syncing NTP time...");
			configTime(system_config::gmtOffset_sec, system_config::daylightOffset_sec, system_config::ntpServer1, system_config::ntpServer2);
		}
	}
	else if (now - last_wifi_retry_tick >= 15000)
	{
		last_wifi_retry_tick = now;
		wifi::retryConnect();
	}

	// 3. UI Render (every 60ms ~ 16 FPS for smooth updates without flickering)
	if (now - last_ui_tick >= 60)
	{
		last_ui_tick = now;
		screen_manager.render(vehicle_metrics);
	}
}
