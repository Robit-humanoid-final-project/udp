## TaskPlanner와 연결하는 토픽

| 토픽 | 발행 → 구독 | 내용 |
|---|---|---|
| `/TeamData` | TaskPlanner → udp_node | 내 로봇의 정보 |
| `/Team2Data` | udp_node → TaskPlanner | 상대 로봇에서 수신한 정보 |

두 토픽 모두 `humanoid_interfaces/msg/TeamData` 형식을 이용한다.

## 파일별 역할

| 파일 | 역할 |
|---|---|
| `src/main.cpp` | YAML 경로를 지정하고 ROS 2와 노드를 실행 |
| `src/udp_gui.cpp` | Qt GUI를 구성하고 통신 설정, 시작 및 종료, 실시간 송수신 데이터 표시를 담당 |
| `include/udp/udp_node.hpp` | 노드가 사용하는 소켓, 함수, 토픽을 선언 |
| `src/udp_node.cpp` | 포트를 열고 송신 콜백과 수신 타이머를 연결|
| `src/udp_sender.cpp` | 내 팀 데이터를 문자열로 변환해 상대에게 송신|
| `src/udp_receiver.cpp` | 상대 패킷을 확인하고 팀 메시지로 복원해 수신 |


## YAML파일 준비 

udp.yaml 파일은 .gitignore에 등록되어 있기 때문에 config/udp.yaml은 장치별로 관리한다.

각 로봇은 IP가 다르고 또한 매번 달라지기 때문에 이와 같이 관리한다.

새로 git clone한 경우, 첫 빌드 전에 udp 패키지 안에 config 폴더를 만들고 udp.yaml을 작성한다. 

yaml파일 형식은 다음과 같다.

```yaml
udp_node:
  ros__parameters:
    peer_ip: "127.0.0.1"
    local_port: 5100
    peer_port: 5100
```


## 빌드 및 실행 

각 NUC의 `~/colcon_ws/src`에 `udp`와 `TeamData.msg`가 포함된 `humanoid_interfaces` 패키지가 있어야 한다.

### Qt 개발 라이브러리 설치

최초 실행 시에만 설치한다

```bash
sudo apt install qt6-base-dev
```

### 패키지 빌드 및 GUI 실행

```bash
cd ~/colcon_ws &&
source /opt/ros/jazzy/setup.bash &&
colcon build --packages-up-to udp &&
source ~/colcon_ws/install/setup.bash &&
ros2 run udp udp_gui
```

## 컴퓨터 한 대에서 테스트

### 터미널 1

UDP GUI를 실행한다.

```bash
cd ~/colcon_ws &&
source /opt/ros/jazzy/setup.bash &&
colcon build --packages-up-to udp &&
source ~/colcon_ws/install/setup.bash &&
ros2 run udp udp_gui
```

GUI가 열리면 초기 설정으로 통신이 자동 시작된다. 아래 설정을 확인한다.

| 항목 | 설정값 |
|---|---|
| 내 포트	| 5100 |
| 상대 IP |	127.0.0.1 또는 내 IP |
| 상대 포트 |	5100 |

설정을 바꾸려면 **통신 종료**를 누르고 값을 수정한 뒤 **통신 시작**을 누른다.

### 터미널 2 

테스트 메시지를 발행한다.

```bash
source ~/colcon_ws/install/setup.bash
ros2 topic pub --once /TeamData humanoid_interfaces/msg/TeamData \
  '{robot_id: 1, robot_x: 1.25, ball_detected: true}'
```

GUI의 송신 및 수신 영역에 동일한 데이터가 표시되면 정상적으로 UDP 통신이 이루어진 것이다.

## 두 컴퓨터에서 테스트

### 1. 네트워크 연결

두 NUC를 동일한 Wi-Fi에 연결한다.

### 2. GUI 실행 및 통신 설정

각 NUC에서 UDP GUI를 실행한다.

```bash
cd ~/colcon_ws &&
source /opt/ros/jazzy/setup.bash &&
colcon build --packages-up-to udp &&
source ~/colcon_ws/install/setup.bash &&
ros2 run udp udp_gui
```

GUI에 자동으로 표시되는 내 IP를 확인하고 상대 NUC의 IP를 입력한다.

설정 예시는 다음과 같다.

| 항목 | NUC 1 | NUC 2 |
|---|---|---|
| 내 IP |	172.100.1.97 | 172.100.3.33 |
| 내 포트 |	5100 | 5100 |
| 상대 IP | 172.100.3.33 | 172.100.1.97 |
| 상대 포트 | 5100 | 5100 |


상대 IP에는 상대방 NUC의 IP를 입력한다.

상대 포트는 상대방 NUC의 내 포트와 일치해야 한다.

동일한 포트 번호를 사용해도 된다.

각 NUC에서 GUI를 실행하면 자동으로 통신을 시작한다. 설정 변경이 필요하면 **통신 종료**를 누르고 값을 수정한 뒤 **통신 시작**을 누른다.

### 3. 테스트 메시지 발행

NUC 1 또는 NUC 2의 새로운 터미널에서 테스트 메시지를 발행한다.

```bash
source ~/colcon_ws/install/setup.bash
ros2 topic pub --once /TeamData humanoid_interfaces/msg/TeamData \
  '{robot_id: 1, robot_x: 1.25, ball_detected: true}'
```

## 참고 

Qt GUI로 실행할 경우 YAML에 작성된 값은 초기 설정값으로 사용되며, GUI에서 상대 IP와 포트 번호를 직접 변경할 수 있다. GUI에서 변경한 값은 YAML 파일에 저장되지 않는다.
