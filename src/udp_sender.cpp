#include "udp/udp_node.hpp"

#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

// /TeamData에서 받은 메시지를 순서대로 문자열로 바꿔 상대 NUC에 UDP로 보낸다.
void UdpNode::send(const TeamData &msg) {
  std::ostringstream out;
  out.imbue(std::locale::classic());
  out << "TEAM3 " << static_cast<unsigned>(msg.robot_id) << ' '
      << static_cast<unsigned>(msg.main_state) << ' ' << static_cast<unsigned>(msg.sub_state)
      << ' ' << static_cast<unsigned>(msg.pass_count)
      << std::setprecision(std::numeric_limits<float>::max_digits10)
      << ' ' << msg.robot_x << ' ' << msg.robot_y << ' ' << msg.robot_theta
      << ' ' << msg.ball_detected << ' ' << msg.ball_x << ' ' << msg.ball_y << ' ' << msg.ball_dist
      << ' ' << msg.coordination_valid << ' ' << static_cast<unsigned>(msg.kicker_id)
      << ' ' << msg.kick_origin_x << ' ' << msg.kick_origin_y << ' ' << msg.receive_target_valid
      << ' ' << msg.receive_target_x << ' ' << msg.receive_target_y << ' ' << msg.penalty_active
      << ' ' << msg.pass_landing_valid << ' ' << (msg.pass_landing_valid ? msg.pass_landing_x : 0.0f)
      << ' ' << (msg.pass_landing_valid ? msg.pass_landing_y : 0.0f)
      << ' ' << (msg.pass_kick_elapsed >= 0.0f ? msg.pass_kick_elapsed : -1.0f);
  const auto packet = out.str();
  if (sendto(socket_.fd, packet.data(), packet.size(), 0,
             reinterpret_cast<const sockaddr *>(&peer_address_), sizeof(peer_address_)) < 0) {
    RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000, "UDP send failed");
  } else {
    last_sent_ = packet;
    ++sent_count_;
  }
}
