# Screens

Every screen of the tracker and its web page. The device screens are what the ESP8266 draws, captured by the display test build. All tasks, times, passwords and addresses are samples.

[Dashboard](#dashboard) · [Focus](#focus) · [Stats](#stats) · [Clock](#clock) · [Analog clock](#analog-clock) · [Brightness](#brightness) · [Start-up](#start-up) · [Web page](#web-page)

## Dashboard

Clock and date, timer, and the current week with today highlighted. Orange means focus and blue means break. The dots count focus sessions until the long break: filled is done, a ring is in progress, and grey is still to come.

| Ready | Focus |
|---|---|
| ![Dashboard before the timer starts](images/dashboard-ready.png) | ![Dashboard during a focus session](images/dashboard.png) |
| **Paused** | **Break** |
| ![Dashboard with the timer paused](images/dashboard-paused.png) | ![Dashboard during a break](images/dashboard-break.png) |
| **Long break** | |
| ![Dashboard during the long break](images/dashboard-long-break.png) | |

## Focus

A large timer and the current task.

| Focus | Paused |
|---|---|
| ![Large timer with the task name](images/focus.png) | ![Large timer, paused](images/focus-paused.png) |
| **Break** | |
| ![Large timer during a break](images/focus-break.png) | |

## Stats

Focus time today, this week and for each day.

<img src="images/stats.png" width="480" alt="Focus time for each day this week">

## Clock

For when you are not working.

<img src="images/clock.png" width="480" alt="Large clock with seconds and the full date">

## Analog clock

Four faces, chosen on the web page. The second hand moves smoothly.

| Classic | Numbers |
|---|---|
| ![Dial with a mark for every minute](images/analog-classic.png) | ![Dial with the numbers 1 to 12](images/analog-numbers.png) |
| **Minimal** | **Full** |
| ![Dial with twelve dots, and a dot for the seconds](images/analog-minimal.png) | ![Dial with marks along the edges of the screen](images/analog-full.png) |

While the timer is in use, two arcs mark the time from its start to its end: one on the rim for the minute hand, and a short one for the hour hand. The part that has passed is darker. Orange means focus, blue means break and grey means paused. A pause moves the end. The rim holds one hour, so a longer timer fills it until its last hour.

| Focus | Break |
|---|---|
| ![Orange arcs from 14:20 to 14:45, with 12:30 left](images/analog-focus.png) | ![Blue arcs during a break](images/analog-break.png) |
| **Paused** | **Focus, full face** |
| ![Grey arcs with the timer paused](images/analog-paused.png) | ![Orange arc along the edges of the screen](images/analog-full-focus.png) |

## Brightness

Set from the web page, from 20% to 100%. The [main README](../README.md#brightness-without-a-backlight-pin) explains how it works.

| 100% | 60% | 20% |
|---|---|---|
| ![Dashboard at full brightness](images/dashboard.png) | ![Dashboard at 60% brightness](images/dashboard-at-60.png) | ![Dashboard at 20% brightness](images/dashboard-at-20.png) |

## Start-up

The setup screen appears only when the tracker cannot join a Wi-Fi network. The address is shown for a few seconds after it connects.

| Connecting | Wi-Fi setup |
|---|---|
| ![Connecting to Wi-Fi](images/wifi-connecting.png) | ![QR code and password for the setup network](images/wifi-setup.png) |
| **Address** | |
| ![Address of the web page](images/address.png) | |

## Web page

On a computer, with the weekly history:

![Timer controls and weekly history in a computer browser](images/web-page.png)

On a phone, as a remote control:

<img src="images/web-page-phone.png" width="320" alt="Timer controls in a phone browser">
