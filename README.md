# home-alarm-system

An ESP32 door alarm: a magnet on the door, the board on the frame, and the chip's built-in hall sensor to tell when the door opens.

## Features

- Boot-time calibration (touch D4 with the door closed, then open)
- Arm and disarm with a capacitive touch on D4; if you arm while the door is open, it waits until the door closes
- Local alarm: three short buzzer pulses and Serial messages
- Optional Telegram alert over Wi-Fi (credentials in a gitignored `secrets.h`). The buzzer still works if Wi-Fi is down; Telegram is best-effort, skipped on failure, and sent at most once every 30 seconds

## Hardware and pins

- ESP32 Dev Module (classic ESP32 with `hallRead()` and a touch pin — not S2/S3/C3)
- A small magnet, close to the ESP32's metal can when the door is shut
- Active buzzer (driven as a digital on/off output)
- USB for power and flashing; 2.4 GHz Wi-Fi if you want Telegram
- Optional: 3D-printed housings in [`3D_print/`](3D_print/)

No extra hall-effect breakout is required.

| Function | GPIO | Notes |
| --- | --- | --- |
| Capacitive touch (calibrate, arm/disarm) | D4 (GPIO 4) | `touchAttachInterrupt`; threshold 40 |
| On-board LED | GPIO 2 | Calibration and status |
| Buzzer | GPIO 13 | Active buzzer; HIGH = on (main sketch only) |

If the open and closed hall readings are too close, setup error-blinks the LED forever — use a stronger magnet or move it closer.

`HallEffect_vrata/HallEffect_vrata.ino` is a smaller door-state demo (same D4 and LED, no buzzer, Wi-Fi, or Telegram).

## Calibration

Hall readings jump around, so the firmware does not treat a single number as open or closed. At boot it averages samples with the door closed and open (each confirmed by touching D4) and records the deviation; a live reading counts as closed when it stays within the allowed error of the closed-door average. Allowed error is `|open average − closed average| − (closed deviation + open deviation)`.

## Setup

1. Install [Arduino IDE](https://www.arduino.cc/en/software) 2.x and [ESP32 board support](https://randomnerdtutorials.com/installing-esp32-arduino-ide-2-0/). Choose **ESP32 Dev Module**.
2. Copy `home-alarm-system/secrets.h.example` to `home-alarm-system/secrets.h`. The main sketch will not compile without that file. Leave the placeholders if you only want the local buzzer; Wi-Fi will fail open and the alarm still works. `secrets.h` is gitignored — do not commit real credentials.
3. For Telegram: in Telegram open [@BotFather](https://t.me/BotFather), send `/newbot`, and copy the token. Open a chat with the bot and press **Start**. Get your numeric chat id from [@userinfobot](https://t.me/userinfobot), or message the bot and read `chat.id` from `https://api.telegram.org/bot<YOUR_TOKEN>/getUpdates`. Then set `WIFI_SSID`, `WIFI_PASSWORD`, `TELEGRAM_BOT_TOKEN`, and `TELEGRAM_CHAT_ID` in `secrets.h`.
4. Open `home-alarm-system/home-alarm-system.ino` (or the `HallEffect_vrata` demo first), set the Serial Monitor to **115200** baud, and upload.

On a break-in the board sounds the buzzer first, then tries to send `ALARM: door opened`. The bot token is never printed to Serial. Other notification transports (ntfy, Pushover, Home Assistant/MQTT, Discord, email, GSM SMS) are described in [docs/Possibilities.md](docs/Possibilities.md); they are not in the firmware.

STL housings for the magnet and the ESP32 are in [`3D_print/`](3D_print/).

## License

MIT. See [LICENSE](LICENSE).
