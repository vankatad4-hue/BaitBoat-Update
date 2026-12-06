#pragma once
#include "tracker_sensor_port.h"
#include "boat_battery_divider.h"
// Example-only profile for host/reference review; it is not included by active firmware.
// Copy locally to tracker_commissioned_config.h only after documenting the exact board,
// wiring, voltage levels and sensor calibration. Every approval flag below stays false.
// The GPIOs and legacy ADC settings are candidates, not an authorized hardware map.
// Return a fail-closed candidate profile; this function never marks hardware commissioned.
inline TrackerSensorConfig trackerLocalProfile(){
 TrackerSensorConfig c{};
 c.pinAuditSigned=false;
 c.gnssRx=5; c.gnssTx=4; c.sda=8; c.scl=7; // R20 candidates; not signed
 c.gnssBaud=115200; // HGLRC M100 PRO manufacturer default UBX NAV-PVT; verify physical output
 c.imuAddress=0x68; // GY-91 MPU-9250 candidate; device identity and bus scan are unverified
 c.adcAddress=0x48; // Retired ADS1115 diagnostic candidate only; not the selected INA231
 c.heading.commissioned=false; // QMC5883L is integrated on M100 PRO; verify I2C scan
 // R27: INA231 selected for BUS-only 3S voltage sense (0x40 candidate).
 // The ADC fields below remain a DISABLED LEGACY ADS1115 diagnostic fixture;
 // tracker_sensor_port.cpp blocks ADS polling after R27 selection. Do not
 // sign this profile or physically connect the old battery divider.
 c.ina231BoardAndWiringSigned=false; // R28: physical board/shunt evidence NOT RUN
 c.ina231DmmCalibrationSigned=false; // R28: DMM calibration NOT RUN
 c.ina231Address=boat_r27::I2C_CANDIDATE_ADDRESS; // 0x40 candidate only
 c.battery={false,BOAT_BATTERY_DIVIDER_RATIO,1.0,0.0,9000,13000};
 return c;
}
