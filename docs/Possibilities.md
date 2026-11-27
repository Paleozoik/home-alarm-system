# Other ways to send a break-in alert

The firmware uses a [Telegram bot](https://core.telegram.org/bots) as the remote channel, plus the local buzzer and LED. Telegram is free, well documented on the ESP32, and does not need a server of my own. It does need Wi-Fi and internet, and Telegram can see the message text.

This note compares alternatives I considered. None of them are implemented here. If you want to swap the transport, keep credentials in the gitignored `secrets.h` and never log tokens or webhook URLs.

## ntfy.sh or self-hosted ntfy

[ntfy](https://ntfy.sh/) is a simple pub-sub service: the ESP32 does one HTTP POST to a topic URL, and the official phone app (or the web app) shows a notification.

- **Cost:** Free on the public ntfy.sh server if you pick a long, unguessable topic name. Paid reserved topics start at about $6/month (Supporter), with Pro and Business tiers above that, as published on ntfy.sh in late 2026. Self-hosting (Raspberry Pi, NAS, or a small VM) is free.
- **Pros:** Almost no code (`HTTPClient` only, no extra library). The public server is enough to try. A self-hosted server on your LAN can still reach a phone that is on the home Wi-Fi (or a VPN) when the internet is down.
- **Cons:** On ntfy.sh the topic name is the password, so a guessable name is a leak. The public server rate-limits. Self-hosting is another box to keep running.
- **Internet:** Required for ntfy.sh. Not required for a LAN self-host, as long as the phone can reach that server.
- **Privacy:** ntfy.sh can see messages on the public server. Self-hosting keeps them in-house.
- **ESP32:** Excellent. One POST, optional headers for title and priority.

## Pushover

[Pushover](https://pushover.net/) is a dedicated push-notification service for iOS, Android, and desktop.

- **Cost:** $4.99 USD one-time per platform (iPhone/iPad, Android, Desktop) after a 30-day trial. No monthly fee for personal use. About 10,000 messages per month are included.
- **Pros:** Reliable, simple HTTPS POST, good mobile clients, priorities including emergency-style alerts.
- **Cons:** Paid after the trial. Two secrets (app token and user key) live in firmware. Needs internet.
- **Internet:** Yes.
- **Privacy:** Pushover can see message content.
- **ESP32:** Excellent. Stock HTTPS is enough; there are ESP32 walk-throughs (for example on Random Nerd Tutorials).

## Home Assistant or MQTT

If you already run [Home Assistant](https://www.home-assistant.io/) or an MQTT broker on the LAN, the ESP32 can publish a door-open event and let HA (or the companion app) notify you.

- **Cost:** Free if you already have HA or a broker (Mosquitto, etc.).
- **Pros:** Very reliable on a local broker. The phone app can still alert you when HA itself has a path out. Fits a wider home-automation setup. Can work when the internet is down, as long as the LAN is up.
- **Cons:** Heavy if you are not already in that ecosystem. More moving parts than a single HTTP POST.
- **Internet:** Not required for LAN MQTT. Internet only if you want off-site notification through HA Cloud or a similar tunnel.
- **Privacy:** Best when the broker stays on your LAN.
- **ESP32:** Excellent libraries (`PubSubClient`, ArduinoHA). ESPHome is another path, but that is a larger rewrite than this sketch.

## Discord webhook

A Discord channel webhook accepts a JSON POST (`{"content":"..."}`) and posts it as a message.

- **Cost:** Free.
- **Pros:** Very little code, easy to test.
- **Cons:** Discord is not a security product. Webhooks can be deleted or leaked. Outages and rate limits are out of your hands.
- **Internet:** Yes.
- **Privacy:** Discord can see the content. The webhook URL is the secret.
- **ESP32:** Excellent — `HTTPClient` plus TLS.

## Email (SMTP)

The board can send mail through an SMTP server (for example Gmail with an app password) using a library such as ESP_Mail_Client.

- **Cost:** Free if you already have a mailbox.
- **Pros:** No extra app; any mail client will do.
- **Cons:** TLS and provider rules are fiddly on an ESP32. Messages often land in spam. Delivery is a poor fit for a time-critical break-in alert.
- **Internet:** Yes.
- **Privacy:** The mail provider can read the message.
- **ESP32:** Usable, but more work than Telegram or ntfy.

## GSM SMS (SIM800L or an LTE module)

A cellular modem sends an SMS without using home Wi-Fi. A cheap option is a SIM800L breakout or a TTGO T-Call board (ESP32 plus SIM800L, often around $11), plus a prepaid nano-SIM. The usual library is [TinyGSM](https://github.com/vshymanskyy/TinyGSM).

- **Cost:** Hardware about €6–15, plus a SIM and per-SMS or package rates in Croatia.
- **Pros:** This is the option that still works if someone unplugs the router or the home internet is down — the main weakness of every Wi-Fi method, including Telegram. Privacy is limited to the mobile carrier.
- **Cons:** The SIM800L is **2G-only**, wants a dedicated ~4 V supply that can handle short 2 A bursts, and needs a decent antenna. Wiring is more work than a software transport. 2G will not last forever.
- **Croatia / 2G:** As of late 2026, 2G is still on. Hrvatski Telekom told Poslovni Dnevnik in January 2026 that 2G would not be switched off before at least 2028. A1 and Telemach had no published shutdown date at that time. For a longer-lived build, an LTE module (A7670, SIM7600, or similar) is the safer hardware choice.
- **Internet:** No home internet. Uses the mobile network.
- **ESP32:** Good (`TinyGSM`, `modem.sendSMS(...)`). Check 2G coverage at the install site before buying a SIM800L.

## What I would pick instead of Telegram

- **ntfy**, starting on ntfy.sh and optionally self-hosted, if you want the smallest HTTP-based design or you care about alerts that still work on the LAN when the internet is down.
- **GSM SMS** (or LTE SMS) later, if the goal is a real backup when home Wi-Fi is cut.

Pushover is the polished paid-push option. Home Assistant / MQTT is the right fit if that stack is already in the house. I would not use email or Discord as the primary break-in channel.
