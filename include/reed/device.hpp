#pragma once

#include <optional>
#include <string>
#include <vector>

#include "protocol.hpp"

namespace reed {

struct DeviceInfo {
  std::string product_id;
  std::string os;
  std::string serial;
  std::string app_version;
  std::string firmware;
  std::string hardware;
  std::vector<std::string> attributes;
};

struct DisplaySettings {
  std::string position = "Top";     // "Top", "Center", "Bottom"
  std::string color = "#FFFFFF";    // hex
  std::string align = "Center";     // "Left", "Center", "Right"
  std::vector<std::string> badges;  // "CPU Badge", "GPU Badge"
  int filter_opacity = 0;           // 0-100
};

struct ScreenConfig {
  std::vector<std::string> media;
  std::string screen_mode = "Full Screen";
  std::string ratio = "2:1";
  std::string play_mode = "Single";
  std::vector<std::string> sysinfo_display;  // max 3 firmware-defined labels
  DisplaySettings settings;
};

struct SysinfoData {
  std::string label;
  std::string value;
  std::string unit;
};

class Device {
 public:
  explicit Device(const std::string& port, bool verbose = false);
  ~Device();

  Device(const Device&) = delete;
  Device& operator=(const Device&) = delete;

  // Auto-detect device by scanning /dev/ttyACM* and attempting handshake
  static std::optional<std::string> find_device(bool verbose = false);

  bool connect();
  void disconnect();
  bool is_connected() const { return fd_ >= 0; }
  const std::string& port() const { return port_; }

  std::optional<Response> send_command(const std::string& request_state,
                                       const std::string& cmd_type,
                                       const std::string& content = "",
                                       bool wait_response = true);

  std::optional<DeviceInfo> handshake();
  std::optional<Response> set_screen_config(const ScreenConfig& config);
  std::optional<Response> set_brightness(int value);
  std::optional<Response> delete_media(const std::vector<std::string>& files);

  // HUD: on-device telemetry overlay support.
  // Firmware renders up to 3 metrics from a fixed label set on top of the
  // configured media. Labels and the PcInfo shape are defined by the cooler.
  std::optional<Response> send_sysinfo(const std::vector<SysinfoData>& data);
  std::optional<Response> set_sysinfo_display(
      const std::vector<std::string>& labels);
  std::optional<Response> send_spec(const std::string& cpu_name,
                                    const std::string& gpu_name);
  std::optional<Response> set_temperature_unit(const std::string& unit);

  // Store a complete Smart Mode fan curve on the device. Must be sent before
  // telemetry is pushed: once the cooler has been given a CPU temperature it
  // drives the LCD fan from its stored curve, and a device with no curve
  // stored stops the fan at 0 °C and at 80 °C and above.
  std::optional<Response> set_fan_curve();

 private:
  std::string port_;
  bool verbose_;
  int fd_ = -1;
  int seq_number_ = 0;

  std::vector<uint8_t> read_response(int timeout_ms = 1000);
};

}  // namespace reed
