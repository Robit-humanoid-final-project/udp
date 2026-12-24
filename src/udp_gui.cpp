#include "udp/udp_node.hpp"
#include "ament_index_cpp/get_package_share_directory.hpp"

#include <QApplication>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkInterface>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <filesystem>
#include <vector>

// Wi-Fi 주소를 우선 표시하고, 다른 활성 IPv4 주소도 보여준다.
static QString localAddresses()
{
  QStringList wifi, other;
  for (const auto &interface : QNetworkInterface::allInterfaces()) {
    if (!interface.flags().testFlag(QNetworkInterface::IsUp) ||
        !interface.flags().testFlag(QNetworkInterface::IsRunning) ||
        interface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
      continue;
    }
    for (const auto &entry : interface.addressEntries()) {
      if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol) {
        continue;
      }
      const QString address = entry.ip().toString() + " (" + interface.name() + ")";
      if (interface.type() == QNetworkInterface::Wifi) {
        wifi.append(address);
      } else {
        other.append(address);
      }
    }
  }
  wifi.append(other);
  return wifi.isEmpty() ? QStringLiteral("연결되지 않음") : wifi.join("\n");
}

static QString formatPacket(const std::string &packet)
{
  if (packet.empty()) {
    return QStringLiteral("데이터 대기 중");
  }
  const QStringList values = QString::fromStdString(packet).split(' ');
  QStringList names = {
    "robot_id", "main_state", "sub_state", "pass_count",
    "robot_x", "robot_y", "robot_theta", "ball_detected",
    "ball_x", "ball_y", "ball_dist", "coordination_valid", "kicker_id",
    "kick_origin_x", "kick_origin_y", "receive_target_valid",
    "receive_target_x", "receive_target_y", "penalty_active"
  };
  if (values.size() >= names.size() + 4) {
    names.append({"pass_landing_valid", "pass_landing_x", "pass_landing_y"});
  }
  if (values.size() == names.size() + 2) {
    names.append("pass_kick_elapsed");
  }
  if (values.size() != names.size() + 1) {
    return QString::fromStdString(packet);
  }
  QStringList lines;
  for (qsizetype i = 0; i < names.size(); ++i) {
    lines.append(names[i] + ": " + values[i + 1]);
  }
  return lines.join("\n");
}

int main(int argc, char **argv)
{
  const auto config = ament_index_cpp::get_package_share_directory("udp") + "/config/udp.yaml";
  std::vector<const char *> args{argv[0]};
  if (std::filesystem::exists(config)) {
    args.insert(args.end(), {"--ros-args", "--params-file", config.c_str(), "--"});
  }
  args.insert(args.end(), argv + 1, argv + argc);
  rclcpp::init(static_cast<int>(args.size()), args.data());

  QApplication app(argc, argv);
  QWidget window;
  window.setWindowTitle("ROBIT UDP Monitor");
  window.resize(780, 720);

  auto *layout = new QVBoxLayout(&window);
  auto *settings = new QGroupBox("통신 설정");
  auto *form = new QFormLayout(settings);
  auto *localIp = new QLabel(localAddresses());
  localIp->setTextInteractionFlags(Qt::TextSelectableByMouse);
  auto *peerIp = new QLineEdit;
  auto *localPort = new QSpinBox;
  auto *peerPort = new QSpinBox;
  localPort->setRange(1, 65535);
  peerPort->setRange(1, 65535);

  // 기존 YAML 값을 GUI의 초기값으로 사용한다.
  auto configNode = std::make_shared<rclcpp::Node>("udp_node");
  peerIp->setText(QString::fromStdString(
    configNode->declare_parameter<std::string>("peer_ip", "127.0.0.1")));
  localPort->setValue(configNode->declare_parameter<int>("local_port", 5100));
  peerPort->setValue(configNode->declare_parameter<int>("peer_port", 5100));
  configNode.reset();

  form->addRow("내 IP", localIp);
  form->addRow("내 포트", localPort);
  form->addRow("상대 IP", peerIp);
  form->addRow("상대 포트", peerPort);
  layout->addWidget(settings);

  auto *buttons = new QHBoxLayout;
  auto *start = new QPushButton("통신 시작");
  auto *stop = new QPushButton("통신 종료");
  stop->setEnabled(false);
  auto *status = new QLabel("대기 중");
  status->setWordWrap(true);
  buttons->addWidget(start);
  buttons->addWidget(stop);
  buttons->addWidget(status, 1);
  layout->addLayout(buttons);

  auto *dataLayout = new QHBoxLayout;
  auto *sentGroup = new QGroupBox("송신 /TeamData");
  auto *receiveGroup = new QGroupBox("수신 /Team2Data");
  auto *sentLayout = new QVBoxLayout(sentGroup);
  auto *receiveLayout = new QVBoxLayout(receiveGroup);
  auto *sentCount = new QLabel("송신 0건");
  auto *receiveCount = new QLabel("수신 0건");
  auto *sent = new QPlainTextEdit("데이터 대기 중");
  auto *received = new QPlainTextEdit("데이터 대기 중");
  sent->setReadOnly(true);
  received->setReadOnly(true);
  sentLayout->addWidget(sentCount);
  sentLayout->addWidget(sent);
  receiveLayout->addWidget(receiveCount);
  receiveLayout->addWidget(received);
  dataLayout->addWidget(sentGroup);
  dataLayout->addWidget(receiveGroup);
  layout->addLayout(dataLayout, 1);

  std::shared_ptr<UdpNode> node;
  rclcpp::executors::SingleThreadedExecutor executor;
  uint64_t previousSent = 0, previousReceived = 0;

  const auto setRunning = [&](bool running) {
    start->setEnabled(!running);
    stop->setEnabled(running);
    peerIp->setEnabled(!running);
    localPort->setEnabled(!running);
    peerPort->setEnabled(!running);
  };

  const auto startCommunication = [&] {
    try {
      rclcpp::NodeOptions options;
      options.parameter_overrides({
        rclcpp::Parameter("peer_ip", peerIp->text().trimmed().toStdString()),
        rclcpp::Parameter("local_port", localPort->value()),
        rclcpp::Parameter("peer_port", peerPort->value())
      });
      node = std::make_shared<UdpNode>(options);
      executor.add_node(node);
      previousSent = previousReceived = 0;
      sentCount->setText("송신 0건");
      receiveCount->setText("수신 0건");
      sent->setPlainText("데이터 대기 중");
      received->setPlainText("데이터 대기 중");
      status->setText("통신 실행 중");
      setRunning(true);
    } catch (const std::exception &error) {
      node.reset();
      status->setText(QStringLiteral("실행 실패: ") + error.what());
    }
  };
  QObject::connect(start, &QPushButton::clicked, startCommunication);

  const auto stopCommunication = [&] {
    if (node) {
      executor.remove_node(node);
      node.reset();
    }
    setRunning(false);
    status->setText("통신 종료");
  };
  QObject::connect(stop, &QPushButton::clicked, stopCommunication);

  // Qt 이벤트 루프에서 ROS 콜백을 실행하므로 화면과 데이터 접근이 같은 스레드에서 이루어진다.
  QTimer rosTimer;
  QObject::connect(&rosTimer, &QTimer::timeout, [&] {
    if (!rclcpp::ok()) {
      app.quit();
      return;
    }
    if (!node) {
      return;
    }
    executor.spin_some(std::chrono::milliseconds(5));
    if (previousSent != node->sentCount()) {
      previousSent = node->sentCount();
      sentCount->setText(QString("송신 %1건").arg(previousSent));
      sent->setPlainText(formatPacket(node->lastSent()));
    }
    if (previousReceived != node->receivedCount()) {
      previousReceived = node->receivedCount();
      receiveCount->setText(QString("수신 %1건").arg(previousReceived));
      received->setPlainText(formatPacket(node->lastReceived()));
    }
  });
  rosTimer.start(10);

  QTimer ipTimer;
  QObject::connect(&ipTimer, &QTimer::timeout, [&] {
    localIp->setText(localAddresses());
  });
  ipTimer.start(2000);

  window.show();
  startCommunication();
  const int result = app.exec();
  rosTimer.stop();
  stopCommunication();
  if (rclcpp::ok()) {
    rclcpp::shutdown();
  }
  return result;
}
