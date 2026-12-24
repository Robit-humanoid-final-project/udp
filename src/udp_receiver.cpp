#include "udp/udp_node.hpp"
#include <sstream>
#include <locale>
#include <cerrno>
#include <cmath>

// 상대 NUC에서 온 UDP 데이터의 형식을 확인하고, TeamData 메시지로 변환해 /Team2Data에 발행한다.
void UdpNode::receive() {
  constexpr int max_packets_per_poll = 32;
  for (int i = 0; i < max_packets_per_poll; ++i) {
    char buffer[256];
    sockaddr_in sender{};
    socklen_t length = sizeof(sender);
    auto bytes_received = recvfrom(socket_.fd, buffer, sizeof(buffer), MSG_TRUNC,
                      reinterpret_cast<sockaddr *>(&sender), &length);
    if (bytes_received < 0) {
      if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
        RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000, "UDP receive failed");
      }
      return;
    }
    if (bytes_received > static_cast<ssize_t>(sizeof(buffer)) ||
        sender.sin_addr.s_addr != peer_address_.sin_addr.s_addr || sender.sin_port != peer_address_.sin_port) {
      continue;
    }
    std::istringstream in(std::string(buffer, bytes_received));
    in.imbue(std::locale::classic());
    std::string tag, extra;
    TeamData msg;
    msg.pass_kick_elapsed = -1.0f;
    unsigned id, main_state, sub_state, passes, kicker_id;
    bool parsed = static_cast<bool>(
        in >> tag >> id >> main_state >> sub_state >> passes
           >> msg.robot_x >> msg.robot_y >> msg.robot_theta >> msg.ball_detected
           >> msg.ball_x >> msg.ball_y >> msg.ball_dist >> msg.coordination_valid >> kicker_id
           >> msg.kick_origin_x >> msg.kick_origin_y >> msg.receive_target_valid
           >> msg.receive_target_x >> msg.receive_target_y >> msg.penalty_active);
    in >> std::ws;
    if (parsed && in.peek() != std::char_traits<char>::eof()) {
      parsed = static_cast<bool>(in >> msg.pass_landing_valid >> msg.pass_landing_x >> msg.pass_landing_y);
    }
    in >> std::ws;
    if (parsed && in.peek() != std::char_traits<char>::eof()) {
      parsed = static_cast<bool>(in >> msg.pass_kick_elapsed);
    }
    const bool valid_packet =
        parsed && tag == "TEAM3" && !(in >> extra) && (id == 1 || id == 2) && main_state <= 4 &&
        sub_state <= 7 && passes <= 255 && kicker_id <= 2 && std::isfinite(msg.robot_x) &&
        std::isfinite(msg.robot_y) && std::isfinite(msg.robot_theta) && std::isfinite(msg.ball_x) &&
        std::isfinite(msg.ball_y) && std::isfinite(msg.ball_dist) && msg.ball_dist >= 0.0f &&
        (!msg.coordination_valid ||
         ((kicker_id == 1 || kicker_id == 2) && std::isfinite(msg.kick_origin_x) &&
          std::isfinite(msg.kick_origin_y))) &&
        (!msg.receive_target_valid ||
         (msg.coordination_valid && std::isfinite(msg.receive_target_x) &&
          std::isfinite(msg.receive_target_y))) &&
        (!msg.pass_landing_valid ||
         (msg.receive_target_valid && std::isfinite(msg.pass_landing_x) && std::isfinite(msg.pass_landing_y))) &&
        std::isfinite(msg.pass_kick_elapsed) && msg.pass_kick_elapsed >= -1.0f;
    if (!valid_packet) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000, "Rejected malformed or incompatible UDP packet");
      continue;
    }
    msg.robot_id = id;
    msg.main_state = main_state;
    msg.sub_state = sub_state;
    msg.pass_count = passes;
    msg.kicker_id = kicker_id;
    peer_data_publisher_->publish(msg);
    last_received_.assign(buffer, bytes_received);
    ++received_count_;
  }
}
