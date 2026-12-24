import rclpy
from rclpy.node import Node
from std_msgs.msg import String


class StudentSubscriber(Node):
    def __init__(self):
        super().__init__('stud_hladun_subscriber')
        self.subscription = self.create_subscription(
            String, '/stud_hladun/message', self.listener_callback, 10)

    def listener_callback(self, msg):
        self.get_logger().info(msg.data)


def main(args=None):
    rclpy.init(args=args)
    node = StudentSubscriber()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()
