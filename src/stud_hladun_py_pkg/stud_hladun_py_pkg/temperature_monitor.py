import rclpy
from rclpy.node import Node
from std_msgs.msg import Float32


class TemperatureMonitor(Node):
    def __init__(self):
        super().__init__('stud_hladun_temperature_monitor')
        self.last_celsius = None
        self.last_fahrenheit = None
        self.subscription_celsius = self.create_subscription(
            Float32, '/stud_hladun/temperature/celsius',
            self.celsius_callback, 10)
        self.subscription_fahrenheit = self.create_subscription(
            Float32, '/stud_hladun/temperature/fahrenheit',
            self.fahrenheit_callback, 10)
        self.timer = self.create_timer(1.0, self.print_temperature)

    def celsius_callback(self, msg):
        self.last_celsius = msg.data

    def fahrenheit_callback(self, msg):
        self.last_fahrenheit = msg.data

    def print_temperature(self):
        celsius = self.format_value(self.last_celsius, '°C')
        fahrenheit = self.format_value(self.last_fahrenheit, '°F')
        self.get_logger().info(
            f'Temperature:\n  Celsius: {celsius}\n  Fahrenheit: {fahrenheit}')

    @staticmethod
    def format_value(value, unit):
        return 'no data' if value is None else f'{value:.1f} {unit}'


def main(args=None):
    rclpy.init(args=args)
    node = TemperatureMonitor()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()
