#pragma once
#include <arpa/inet.h>
#include <unistd.h>
#include "humanoid_interfaces/msg/team_data.hpp"
#include "rclcpp/rclcpp.hpp"

using TeamData = humanoid_interfaces::msg::TeamData;

struct Socket {
  int fd = ::socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
  Socket() = default;
  Socket(const Socket &) = delete;
  Socket &operator=(const Socket &) = delete;

  ~Socket() {
    if (fd >= 0) {
      ::close(fd);
    }
  }
};

class UdpNode : public rclcpp::Node {
public:
  explicit UdpNode(const rclcpp::NodeOptions &options = rclcpp::NodeOptions());
  const std::string &lastSent() const { return last_sent_; }
  const std::string &lastReceived() const { return last_received_; }
  uint64_t sentCount() const { return sent_count_; }
  uint64_t receivedCount() const { return received_count_; }

private:
  void send(const TeamData &msg);
  void receive();

  std::string last_sent_;
  std::string last_received_;
  uint64_t sent_count_ = 0;
  uint64_t received_count_ = 0;
  Socket socket_;
  sockaddr_in peer_address_{};
  rclcpp::Publisher<TeamData>::SharedPtr peer_data_publisher_;
  rclcpp::Subscription<TeamData>::SharedPtr local_data_subscription_;
  rclcpp::TimerBase::SharedPtr receive_timer_;
};
