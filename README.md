# Самостійна робота 1: ROS 2 та micro-ROS

Студент: Гладун Роман, група РТ-3

## 1. Опис складових системи

### Схема системи
    stud_hladun_publisher -> /stud_hladun/message -> subscriber_1, _2, _3
    (заплановано, не перевірено) DS18B20 -> ESP32 (stud_hladun_esp32) -> USB -> micro-ROS Agent -> DDS
    DDS -> /stud_hladun/temperature/{celsius,fahrenheit} -> temperature_monitor

### Пакети та прошивка
- `stud_hladun_cpp_pkg`: publisher на C++, 2 Hz.
- `stud_hladun_py_pkg`: subscriber і монітор температури на Python.
- `esp32_firmware`: вимірювання DS18B20, перерахунок у °F, публікація 1 Hz, повторне підключення.

### Прошивка ESP32
```cpp
#include <micro_ros_arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/float32.h>

const int SENSOR_PIN = 4;
const unsigned long PERIOD_MS = 1000;

OneWire oneWire(SENSOR_PIN);
DallasTemperature sensor(&oneWire);

rcl_allocator_t allocator;
rclc_support_t support;
rcl_node_t node;
rcl_publisher_t celsiusPub, fahrenheitPub;
rcl_timer_t timer;
rclc_executor_t executor;
bool connected = false;

void initSensor() {
  sensor.begin();
  sensor.setWaitForConversion(false);
  sensor.requestTemperatures();
}

bool readTemperature(float &celsius) {
  celsius = sensor.getTempCByIndex(0);
  sensor.requestTemperatures();
  return celsius != DEVICE_DISCONNECTED_C;
}

float toFahrenheit(float celsius) {
  return celsius * 9.0f / 5.0f + 32.0f;
}

void publishTemperature(rcl_timer_t *, int64_t) {
  float celsius;
  if (!readTemperature(celsius)) return;

  std_msgs__msg__Float32 c, f;
  c.data = celsius;
  f.data = toFahrenheit(celsius);
  if (rcl_publish(&celsiusPub, &c, NULL) != RCL_RET_OK) connected = false;
  if (rcl_publish(&fahrenheitPub, &f, NULL) != RCL_RET_OK) connected = false;
}

bool initMicroRos() {
  allocator = rcl_get_default_allocator();
  const rosidl_message_type_support_t *type =
      ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32);

  if (rclc_support_init(&support, 0, NULL, &allocator) != RCL_RET_OK) return false;
  executor = rclc_executor_get_zero_initialized_executor();

  return rclc_node_init_default(&node, "stud_hladun_esp32", "", &support) == RCL_RET_OK
      && rclc_publisher_init_default(&celsiusPub, &node, type,
             "/stud_hladun/temperature/celsius") == RCL_RET_OK
      && rclc_publisher_init_default(&fahrenheitPub, &node, type,
             "/stud_hladun/temperature/fahrenheit") == RCL_RET_OK
      && rclc_timer_init_default(&timer, &support, RCL_MS_TO_NS(PERIOD_MS),
             publishTemperature) == RCL_RET_OK
      && rclc_executor_init(&executor, &support.context, 1, &allocator) == RCL_RET_OK
      && rclc_executor_add_timer(&executor, &timer) == RCL_RET_OK;
}

void destroyMicroRos() {
  rmw_context_t *context = rcl_context_get_rmw_context(&support.context);
  (void) rmw_uros_set_context_entity_destroy_session_timeout(context, 0);

  rclc_executor_fini(&executor);
  (void) rcl_timer_fini(&timer);
  (void) rcl_publisher_fini(&celsiusPub, &node);
  (void) rcl_publisher_fini(&fahrenheitPub, &node);
  (void) rcl_node_fini(&node);
  rclc_support_fini(&support);
}

void maintainConnection() {
  static unsigned long lastPing = 0;

  if (millis() - lastPing >= 1000) {
    lastPing = millis();
    bool agentAlive = rmw_uros_ping_agent(100, 3) == RMW_RET_OK;

    if (!connected && agentAlive) {
      connected = initMicroRos();
      if (!connected) destroyMicroRos();
    } else if (connected && !agentAlive) {
      connected = false;
      destroyMicroRos();
    }
  }
}

void setup() {
  set_microros_transports();
  initSensor();
}

void loop() {
  maintainConnection();
  if (connected) rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10));
}
```

## 2. Списки nodes та topics

Nodes: publisher, subscriber_1..3, esp32, temperature_monitor (усі з префіксом `stud_hladun_`).
Topics: `/stud_hladun/message` (String), `/stud_hladun/temperature/celsius` і `/fahrenheit` (Float32).

## 3. Таблиця класів

| Клас | Батьківський | Поля | Методи |
|---|---|---|---|
| StudentPublisher | rclcpp::Node | publisher_, timer_, counter_ | timer_callback() |
| StudentSubscriber | Node | subscription | listener_callback() |
| TemperatureMonitor | Node | subscription_celsius, subscription_fahrenheit, last_celsius, last_fahrenheit, timer | celsius_callback(), fahrenheit_callback(), print_temperature(), format_value() |

## 4. Команди збірки та запуску

    colcon build
    source install/setup.bash
    ros2 run stud_hladun_cpp_pkg stud_hladun_publisher
    ros2 run stud_hladun_py_pkg stud_hladun_subscriber --ros-args -r __node:=stud_hladun_subscriber_1
    ros2 run stud_hladun_py_pkg stud_hladun_subscriber --ros-args -r __node:=stud_hladun_subscriber_2
    ros2 run stud_hladun_py_pkg stud_hladun_subscriber --ros-args -r __node:=stud_hladun_subscriber_3
    ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200
    ros2 run stud_hladun_py_pkg stud_hladun_temperature_monitor

micro-ROS Agent збирається окремо за інструкцією micro_ros_setup.

## 5. Відповіді на пункти «У звіті»

> Виконано та перевірено частини A і B (етапи 1–7) в Ubuntu 24.04.5 (Live-режим у VirtualBox) з ROS 2 Jazzy.
> Апаратну частину (етапи 8–12) не виконано: прошивку ESP32 і монітор температури не перевірено на обладнанні, вимірювань немає.

### Етап 1. Workspace
    $ printenv | grep ROS
    ROS_VERSION=2
    ROS_PYTHON_VERSION=3
    ROS_AUTOMATIC_DISCOVERY_RANGE=SUBNET
    ROS_DISTRO=jazzy
    $ echo $AMENT_PREFIX_PATH
    /home/ubuntu/ros2_stud_hladun_ws/install/stud_hladun_py_pkg:/home/ubuntu/ros2_stud_hladun_ws/install/stud_hladun_cpp_pkg:/opt/ros/jazzy

![Змінні середовища](docs/stage1_env.png)

| Каталог | Призначення |
|---|---|
| src | вихідний код packages |
| build | проміжні файли збірки |
| install | встановлені packages і скрипти setup |
| log | журнали colcon |

Workspace (overlay) підключається після `/opt/ros/jazzy/setup.bash` (underlay), бо доповнює системний ROS 2 і залежить від нього. Однойменні packages з overlay мають пріоритет.

### Етап 2. Збірка
`colcon build` завершився успішно: `Summary: 2 packages finished`.

### Етап 5. Дослідження через CLI
Вузол `rqt_gui_py_node` у списку належить запущеному rqt_graph.

```
$ ros2 node list
/rqt_gui_py_node_36119
/stud_hladun_publisher
/stud_hladun_subscriber_1
/stud_hladun_subscriber_2
/stud_hladun_subscriber_3

$ ros2 topic list
/parameter_events
/rosout
/stud_hladun/message

$ ros2 node info /stud_hladun_publisher
/stud_hladun_publisher
  Subscribers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
    /stud_hladun/message: std_msgs/msg/String
  Service Servers:
    /stud_hladun_publisher/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /stud_hladun_publisher/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /stud_hladun_publisher/get_parameters: rcl_interfaces/srv/GetParameters
    /stud_hladun_publisher/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /stud_hladun_publisher/list_parameters: rcl_interfaces/srv/ListParameters
    /stud_hladun_publisher/set_parameters: rcl_interfaces/srv/SetParameters
    /stud_hladun_publisher/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:


$ ros2 topic info /stud_hladun/message
Type: std_msgs/msg/String
Publisher count: 1
Subscription count: 3

$ ros2 interface show std_msgs/msg/String
# This was originally provided as an example message.
# It is deprecated as of Foxy
# It is recommended to create your own semantically meaningful message.
# However if you would like to continue using this please use the equivalent in example_msgs.

string data

$ ros2 topic echo /stud_hladun/message --once
data: 'Hladun | Message #98'
---

$ ros2 topic hz /stud_hladun/message
average rate: 2.017
    min: 0.440s max: 0.542s std dev: 0.04220s window: 3
average rate: 2.044
    min: 0.432s max: 0.551s std dev: 0.04683s window: 6
average rate: 2.022
    min: 0.432s max: 0.551s std dev: 0.04596s window: 8
average rate: 2.023
    min: 0.432s max: 0.551s std dev: 0.03972s window: 11
average rate: 1.981
    min: 0.432s max: 0.627s std dev: 0.05087s window: 13
```

### Етап 6
Publisher публікує кожне повідомлення один раз у topic. Усі три nodes підписані на цей topic, тому DDS доставляє повідомлення кожному з них. Publisher не потрібно знати кількість підписників.
Service був би потрібен, якби node мав надіслати запит і отримати на нього конкретну відповідь.

### Етап 7. rqt_graph
Повний граф:

![Повний граф](docs/graph_all.png)

Без subscriber_3:

![Без subscriber_3](docs/graph_without_sub3.png)

Без publisher:

![Без publisher](docs/graph_without_publisher.png)

Після зупинки subscriber_3 з графа зникли його node і стрілка від topic до нього. Topic залишився, бо publisher та два інші subscribers продовжували ним користуватися. Після зупинки publisher зникли його node і стрілка до topic, а topic залишився, бо на нього досі підписані три subscribers. У першому випадку зник один отримувач і повідомлення далі надходили іншим, а в другому зникло джерело і повідомлення перестали надходити.

## 6. Висновки
Створено workspace з двома packages, запущено C++ publisher і три Python subscribers з одного класу. Виміряна частота публікації близько 2 Hz.

Що спрацювало не з першого разу:
- Firefox показував помилку безпеки, а дата у віртуальній машині була неправильною. Дату виправлено через `timedatectl`.
- `unzip` не знайшов архів, бо його ще не було завантажено, а `colcon build` у домашній папці зібрав сторонній пакет. Після завантаження архіву збірку виконано в папці workspace.
- Після експерименту з графом publisher не був запущений (`Publisher count: 0`), тому `echo` не отримував повідомлень. Після його запуску все запрацювало.
