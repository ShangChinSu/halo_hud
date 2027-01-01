#pragma once

#include <stdint.h>

struct MotionState {
    float speed_mps = 0.0f;
    float climb_rate_mps = 0.0f;
    float alt_rel_m = 0.0f;
    uint32_t seq = 0;
};

struct AttitudeState {
    float qw = 0.0f;
    float qx = 0.0f;
    float qy = 0.0f;
    float qz = 0.0f;
    uint32_t seq = 0;
};

struct GnssState {
    double lat_deg = 0.0;
    double lon_deg = 0.0;
    float alt_msl_m = 0.0f;
    uint32_t sat_count = 0;
    uint32_t fix_type = 0;
    bool has_hdop = false;
    float hdop = 0.0f;
    bool has_heading_deg = false;
    float heading_deg = 0.0f;
    bool has_speed_mps = false;
    float speed_mps = 0.0f;
    uint32_t seq = 0;
};

struct ImuState {
    float ax_mps2 = 0.0f;
    float ay_mps2 = 0.0f;
    float az_mps2 = 0.0f;
    float gx_rps = 0.0f;
    float gy_rps = 0.0f;
    float gz_rps = 0.0f;
    float temp_c = 0.0f;
    float dt_sec = 0.0f;
    uint32_t seq = 0;
};

struct TripState {
    float avg_speed_mps = 0.0f;
    float distance_m = 0.0f;
    uint32_t elapsed_sec = 0;
    uint32_t seq = 0;
};

struct BikeState {
    float cadence_rpm = 0.0f;
    bool ble_connected = false;
    uint32_t seq = 0;
};

struct NavigationState {
    float distance_to_go_m = 0.0f;
    uint32_t remaining_waypoints = 0;
    uint32_t seq = 0;
};

struct RideMetrics {
    float distance = 0.0f;
    uint32_t elapsed = 0;
    float avg_speed = 0.0f;
    float max_speed = 0.0f;
    uint32_t rest_start_time_s = 0;
    float rest_start_dist_m = 0.0f;
    uint32_t rest_limit_min = 40;
    uint32_t rest_limit_km = 15;

    uint32_t rest_elapsed_s() const {
        return elapsed >= rest_start_time_s ? elapsed - rest_start_time_s : 0;
    }

    float rest_dist_m() const {
        return distance >= rest_start_dist_m ? distance - rest_start_dist_m : 0.0f;
    }

    void reset_rest() {
        rest_start_time_s = elapsed;
        rest_start_dist_m = distance;
    }

    void reset_trip() {
        distance = 0.0f;
        elapsed = 0;
        avg_speed = 0.0f;
        max_speed = 0.0f;
        rest_start_time_s = 0;
        rest_start_dist_m = 0.0f;
    }
};

struct TelemetryState {
    MotionState motion;
    AttitudeState attitude;
    GnssState gnss;
    ImuState imu;
    TripState trip;
    BikeState bike;
    NavigationState navigation;
    RideMetrics ride;
};
