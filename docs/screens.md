# Screens

Every screen of the tracker and its web page. The device screens are what the ESP8266 draws, captured by the display test build. All tasks, times, passwords and addresses are samples.

[Dashboard](#dashboard) · [Focus](#focus) · [Stats](#stats) · [Clock](#clock) · [Brightness](#brightness) · [Start-up](#start-up) · [Web page](#web-page)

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

<img src="images/clock.png" width="480" alt="Large clock and full date">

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
