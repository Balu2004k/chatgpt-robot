# ChatGPT AI Robot - ESP32-S3 Firmware

Complete firmware for ESP32-S3 based AI robot with dual OLED eyes, obstacle avoidance, and audio feedback.

## 📋 Hardware Requirements

- **ESP32-S3-N16R8** Type-C Module
- **2x 1.3" OLED** Displays (SH1106, I2C) - 0x3C and 0x3D
- **3x HC-SR04** Ultrasonic Sensors (Front, Left, Right)
- **L298N** Motor Driver Module
- **2x DC Motors** with wheels
- **DFPlayer Mini** MP3 Module + Speaker
- **KY-038** Sound Sensor
- **MT3608** Boost Converter (7.4V → 5V)
- **TP4056** Charging Module
- **2x 18650** Batteries (7.4V)

## 📁 File Structure

```
ChatGPT_AI_Robot/
├── ChatGPT_AI_Robot.ino        ← Main program file
│
├── config/
│   ├── pin_config.h            ← GPIO pin assignments
│   ├── wifi_config.h           ← WiFi credentials (update this!)
│   └── system_config.h         ← System settings
│
├── core/
│   ├── robot_state.h           ← State machine
│   ├── task_manager.h          ← Non-blocking scheduler
│   └── power_monitor.h         ← Battery monitoring
│
├── modules/
│   ├── motors.h                ← L298N motor control
│   ├── ultrasonic.h            ← Obstacle detection
│   ├── oled_display.h          ← Display management
│   ├── faces.h                 ← Eye animations
│   ├── dfplayer.h              ← Audio playback
│   ├── ky038.h                 ← Sound sensor
│   ├── inmp441_audio.h         ← Microphone (future)
│   └── buttons.h               ← Button input (future)
│
└── README.md                   ← This file
```

## 🔧 Installation Steps

### 1. Install Arduino IDE

Download and install Arduino IDE 2.x from [arduino.cc](https://www.arduino.cc/en/software)

### 2. Install ESP32 Board Support

1. Open Arduino IDE
2. Go to: **File → Preferences**
3. Add to "Additional Board Manager URLs":
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
4. Go to: **Tools → Board → Boards Manager**
5. Search for "ESP32" and install **"esp32 by Espressif Systems"**

### 3. Install Required Libraries

Go to: **Tools → Manage Libraries** and install:

- **Adafruit GFX Library** (by Adafruit)
- **Adafruit SH110X** (by Adafruit)
- **DFRobotDFPlayerMini** (by DFRobot)

### 4. Configure WiFi (Optional)

Open `config/wifi_config.h` and update:

```cpp
const char* WIFI_SSID = "YourWiFiName";
const char* WIFI_PASSWORD = "YourPassword";
const char* SERVER_HOST = "192.168.1.100";  // Your PC's IP
```

### 5. Prepare SD Card for Audio

Format a microSD card as **FAT32** and create this structure:

```
SD Card/
└── mp3/
    ├── 0001.mp3  (Hello, I'm awake!)
    ├── 0002.mp3  (I'm listening)
    ├── 0003.mp3  (Let me think...)
    ├── 0004.mp3  (Moving)
    ├── 0005.mp3  (Obstacle detected!)
    ├── 0006.mp3  (Turning)
    ├── 0007.mp3  (Battery low)
    ├── 0008.mp3  (Error)
    ├── 0009.mp3  (Goodbye!)
    └── 0010.mp3  (Happy sound)
```

### 6. Upload to ESP32

1. Connect ESP32-S3 via USB-C
2. Select board: **Tools → Board → ESP32S3 Dev Module**
3. Select port: **Tools → Port → (your port)**
4. Configure:
   - **USB CDC On Boot:** Enabled
   - **Upload Speed:** 115200
5. Click **Upload** button (→)

## 🎮 Serial Commands

Open Serial Monitor (115200 baud) and try these commands:

### Movement
- `forward` or `f` - Move forward
- `backward` or `b` - Move backward  
- `left` or `l` - Turn left
- `right` or `r` - Turn right
- `stop` or `s` - Stop motors
- `auto` - Toggle autonomous mode

### Expressions
- `happy` - Show happy face
- `sad` - Show sad face
- `surprised` - Show surprised face
- `angry` - Show angry face
- `blink` - Blink eyes
- `think` - Thinking animation

### Status
- `status` - System status
- `sensors` - Sensor readings
- `battery` - Battery voltage
- `info` - Full system info

### Tests
- `test motors` - Test motor functions
- `test sensors` - Test ultrasonic sensors
- `test audio` - Test audio playback
- `test sound` - Test clap detection
- `test all` - Run all tests

Type `help` for complete command list.

## 🔍 Troubleshooting

### OLED Displays Not Working
- Check I2C addresses (use I2C scanner)
- Verify SDA/SCL connections
- Try addresses 0x3C and 0x3D
- Check 5V power supply

### Motors Not Moving
- Check L298N power (7.4V from battery)
- Verify IN1-IN4 and ENA/ENB pins
- Test with `test motors` command
- Check motor wire connections

### DFPlayer Not Working
- Ensure SD card is FAT32 format
- Verify files in `/mp3/` folder
- Check TX/RX pins (crossed)
- Use 1K resistor on TX line

### Ultrasonic Sensors Not Reading
- Check TRIG/ECHO pin connections
- Verify 5V power supply
- Test with `test sensors` command
- Ensure sensors face outward

### Compilation Errors
- Update ESP32 board support to latest
- Install all required libraries
- Check all files are in correct folders
- Verify file structure matches above

## 🔋 Battery Safety

- **Minimum Voltage:** 6.5V (stop motors)
- **Low Warning:** 6.8V (audio alert)
- **Full Charge:** 8.4V
- Monitor with: `battery` command

The robot will automatically:
- Warn when battery is low
- Stop motors if voltage critical
- Display battery level on request

## 🎯 Next Steps

### Add Voice Input (Optional)
1. Connect INMP441 microphone
2. Uncomment in main file:
   ```cpp
   #include "modules/inmp441_audio.h"
   ```
3. Initialize in setup()

### Add ChatGPT Integration
1. Update WiFi config with credentials
2. Set up Node.js server (separate project)
3. Send commands to API
4. Receive audio responses

### Add Manual Buttons
1. Connect buttons to GPIO pins
2. Update `pin_config.h`
3. Uncomment button module
4. Set up callbacks

## 📊 Pin Usage Reference

| Component | ESP32 Pin | Notes |
|-----------|-----------|-------|
| I2C SDA | GPIO 21 | OLEDs |
| I2C SCL | GPIO 22 | OLEDs |
| UART RX | GPIO 16 | DFPlayer |
| UART TX | GPIO 17 | DFPlayer |
| US Front Trig | GPIO 26 | Ultrasonic |
| US Front Echo | GPIO 27 | Ultrasonic |
| US Left Trig | GPIO 14 | Ultrasonic |
| US Left Echo | GPIO 12 | Ultrasonic |
| US Right Trig | GPIO 33 | Ultrasonic |
| US Right Echo | GPIO 32 | Ultrasonic |
| Motor A IN1 | GPIO 25 | L298N |
| Motor A IN2 | GPIO 23 | L298N |
| Motor A ENA | GPIO 13 | PWM |
| Motor B IN3 | GPIO 19 | L298N |
| Motor B IN4 | GPIO 18 | L298N |
| Motor B ENB | GPIO 15 | PWM |
| Sound Analog | GPIO 34 | KY-038 |
| Sound Digital | GPIO 35 | KY-038 |
| Status LED | GPIO 2 | Built-in |

## 📝 License

This project is open-source for educational purposes.

## 🤝 Contributing

Found a bug? Have a suggestion? Open an issue or pull request!

## ⚠️ Important Notes

1. **Double-check wiring** before powering on
2. **Always use common ground** for all components
3. **Set MT3608 to 5V** before connecting
4. **Never reverse battery polarity**
5. **Test modules individually** before full assembly

## 🎉 Have Fun!

Your robot is now ready to explore! Type commands in Serial Monitor to control it, or let it roam autonomously with the `auto` command.

Happy building! 🤖