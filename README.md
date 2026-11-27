# home-alarm-system

A small door alarm I built around an ESP32 and a magnet. I mount the magnet on the door and the ESP32 on the frame so the chip sits next to the magnet when the door is closed. The ESP32's on-chip hall sensor can tell when the magnet is close and when it is not, which is enough to know whether the door just opened.

When the system is armed and the door opens, the board sounds a local buzzer, flashes the on-board LED during calibration and status, and tries to send a Telegram message. The buzzer still works if Wi-Fi is down; the Telegram send is best-effort and is skipped rather than blocking the alarm.

I also included 3D-printable housings so the magnet and the board can be screwed to the door and frame instead of being glued in place.

## Features

- Door open/closed detection with the ESP32's built-in hall sensor and a nearby magnet
- One-time calibration at boot (touch a pad when the door is closed, then when it is open)
- Arm and disarm with a capacitive touch on pin D4
- If you arm the system while the door is already open, it waits until the door closes and then starts watching
- Local alarm: three short pulses on a buzzer, plus Serial messages
- Telegram break-in alert over Wi-Fi (optional; credentials stay in a gitignored `secrets.h`)
- Graceful behaviour when Wi-Fi is missing: setup and the local alarm continue, and Telegram is retried with short timeouts and a 30-second send interval
- STL files for 3D-printed housings in [`3D_print/`](3D_print/)

## Hardware

- ESP32 Dev Module (or a compatible ESP32 board that exposes `hallRead()` and a touch pin)
- A small permanent magnet on the door, close to the ESP32's metal can / hall sensor when the door is shut
- Active buzzer (the main sketch drives it as a digital on/off output)
- USB cable for power and flashing
- Optional: the 3D-printed housings in `3D_print/` and a couple of screws
- Wi-Fi, if you want Telegram alerts

No extra hall-effect breakout is required. The firmware uses the sensor built into the ESP32.

### Wiring and pins

These are the pins the firmware actually uses:

| Function | GPIO | Notes |
| --- | --- | --- |
| Capacitive touch (arm/disarm, and calibration confirm) | D4 (GPIO 4) | `touchAttachInterrupt`; threshold 40 |
| On-board LED | GPIO 2 | Lights during calibration feedback; in the simpler sketch it also tracks "door closed" |
| Buzzer | GPIO 13 | Active buzzer; HIGH = on. Used by the main sketch only |

Power the board from USB (or a 5 V supply on the 5 V pin, with a common ground). Place the magnet so it clearly changes the hall reading between open and closed. If the difference is too small, the firmware stops in an error loop and blinks the LED — use a stronger magnet or move it closer.

The companion sketch `HallEffect_vrata/HallEffect_vrata.ino` is a smaller calibration and door-state demo. It uses the same touch pin (D4) and LED (GPIO 2). It comments a possible buzzer on pin 5, but that line is left disabled; the full alarm sketch uses pin 13. That demo does not use Wi-Fi or Telegram.

## How calibration works

Hall readings on the ESP32 jump around, so the firmware does not treat a single number as "open" or "closed".

At boot it walks you through two measurements, confirmed by touching pin D4:

1. Close the door, touch the pad. It averages 100 raw `hallRead()` samples for a closed-door mean, then samples again to record the worst-case deviation.
2. Open the door, touch the pad. It does the same for the open-door position.

If the gap between the two averages is smaller than the two deviations added together, the magnet is too weak or too far away and setup fails (LED blinks forever). Otherwise it computes an allowed error:

`allowed error = |open average − closed average| − (closed deviation + open deviation)`

While running, a reading counts as "closed" when it is within that allowed error of the closed-door average. Averaging 10 samples at a time keeps short spikes from flipping the state.

`HallEffect_vrata` is the same idea without arming, the buzzer, or Telegram: after calibration, the LED (and Serial) simply follow the door state. It is a useful first check before you flash the full alarm sketch.

## Setup and flashing

1. Install [Arduino IDE](https://www.arduino.cc/en/software) 2.x.
2. Add ESP32 board support. I followed the steps at [Random Nerd Tutorials: Installing the ESP32 Arduino Core](https://randomnerdtutorials.com/installing-esp32-arduino-ide-2-0/).
3. In *Tools → Board*, choose **ESP32 Dev Module** (or the matching name for your board).
4. For Telegram, copy `home-alarm-system/secrets.h.example` to `home-alarm-system/secrets.h` and fill in your Wi-Fi and bot values (see below). The sketch will not compile without that file. Leave the placeholders if you only want the local buzzer; Wi-Fi will fail open and the alarm still works.
5. Open `home-alarm-system/home-alarm-system.ino` for the full alarm, or `HallEffect_vrata/HallEffect_vrata.ino` to test the sensor first.
6. Set the Serial Monitor to **115200** baud.
7. Connect the ESP32 over USB, select the port, and upload.

`secrets.h` is gitignored. Do not commit real passwords, bot tokens, or chat ids.

## Telegram alerts

Remote alerts use the Telegram Bot API over HTTPS (`WiFiClientSecure` and `HTTPClient` from the ESP32 Arduino core). No extra Arduino library is required.

1. In Telegram, open [@BotFather](https://t.me/BotFather) and send `/newbot`. Follow the prompts and copy the bot token it gives you.
2. Open a chat with your new bot and press **Start**. A bot cannot message you until you have done this.
3. Get your numeric chat id. One simple way is to message [@userinfobot](https://t.me/userinfobot), or to send a message to your bot and open `https://api.telegram.org/bot<YOUR_TOKEN>/getUpdates` in a browser and read `chat.id`. For a group, add the bot and use the group chat id (often a negative number).
4. Copy `home-alarm-system/secrets.h.example` to `home-alarm-system/secrets.h` and set:

   - `WIFI_SSID` and `WIFI_PASSWORD` — 2.4 GHz Wi-Fi the ESP32 can join
   - `TELEGRAM_BOT_TOKEN` — the token from BotFather
   - `TELEGRAM_CHAT_ID` — your numeric chat id

5. Flash the main sketch. After calibration, the board tries to join Wi-Fi for a few seconds. If that fails, Serial reports it and the local alarm still runs. On a break-in it sounds the buzzer first, then tries to send `ALARM: door opened`. Telegram sends are at most once every 30 seconds so a door that stays open cannot flood the chat. The bot token is never printed to Serial.

If you would rather use ntfy, Pushover, Home Assistant/MQTT, a Discord webhook, email, or a GSM SMS module instead of Telegram, see [docs/Possibilities.md](docs/Possibilities.md). Those options are documented only; they are not in the firmware.

## 3D-printed housings

The `3D_print/` folder has STL files for housings I designed so the magnet and the ESP32 can be screwed in place (and moved if the first position is a bad fit):

- `security.stl` / `security1.stl` — individual holders
- `security_both.stl` — both holders together

I deliberately did not permanently fix the magnet and board to a door, so placement can be adjusted.

## Project status and roadmap

This is a working personal project, not a commercial security system. The hall-sensor calibration, arm/disarm touch control, local buzzer, and optional Telegram alert are in place. I have not hardened it against power loss, tampering, or a disabled router (Telegram needs the home internet; the buzzer does not).

Possible next steps:

- A clearer LED pattern for armed / disarmed / error
- Photos of a finished install
- A second, internet-independent channel (for example GSM SMS) if this is used as more than a demo — see [docs/Possibilities.md](docs/Possibilities.md)

## Contributing

Bug reports, hardware notes, and small improvements are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE).
