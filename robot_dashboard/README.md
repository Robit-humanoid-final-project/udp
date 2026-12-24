# Robot Dashboard

기존에 실행한 GameController, IMU, Localization, Navigation, UDP, Vision 창을 한 화면에 표시한다. 노드를 새로 실행하지 않으며 통합 UI를 닫아도 원본 창은 유지된다.

## 설치 및 빌드

Ubuntu 24.04, ROS 2 Jazzy, Xorg 환경에서 실행한다.

```bash
sudo apt install python3-pyqt5 x11-utils libxcb-composite0 libqt5x11extras5
cd ~/colcon_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-select robot_dashboard
source install/setup.bash
```

## 실행

기존 방식대로 각 패키지를 실행한 뒤 같은 PC에서 아래 명령어를 실행한다.

```bash
source ~/colcon_ws/install/setup.bash
ros2 run robot_dashboard split_ui
```

원본 창은 최소화하지 않고 통합 UI 뒤에 둔다. 창이 보이지 않으면 **창 다시 찾기**를 누른다.

## 직접 조작

GameController와 IMU는 원본 창이 하나씩 감지되면 자동으로 연결된다. **직접 조작 중** 표시가 뜨면 패널에서 바로 조작할 수 있다. 경기 상태 변경, 페널티, IMU 보정은 실행 중인 노드에 즉시 적용된다.

통합 UI를 정상 종료하면 두 원본 창이 바탕화면으로 돌아간다. 다른 네 패널은 보기 전용이며 **원본 열기**로 조작한다.
