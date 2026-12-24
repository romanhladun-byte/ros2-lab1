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
