# ===== CONFIG =====
FQBN = esp8266:esp8266:nodemcuv2
PORT = /dev/ttyUSB0
SKETCH = motor_server.ino

# ===== COMMANDS =====

compile:
	arduino-cli compile --fqbn $(FQBN)

upload:
	arduino-cli upload -p $(PORT) --fqbn $(FQBN)

monitor:
	arduino-cli monitor -p $(PORT) -c baudrate=115200

all: compile upload
