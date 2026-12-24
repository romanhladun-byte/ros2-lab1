from setuptools import find_packages, setup

package_name = 'stud_hladun_py_pkg'

setup(
    name=package_name,
    version='0.0.1',
    packages=find_packages(),
    data_files=[
        ('share/ament_index/resource_index/packages', ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='hladun',
    maintainer_email='student@example.com',
    description='Self-study work 1',
    license='MIT',
    entry_points={
        'console_scripts': [
            'stud_hladun_subscriber = stud_hladun_py_pkg.student_subscriber:main',
            'stud_hladun_temperature_monitor = stud_hladun_py_pkg.temperature_monitor:main',
        ],
    },
)
