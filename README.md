# SmartSafe IoT Project
# SmartSafe – Smart Electronic Safe

## Project Overview
SmartSafe is a smart security system designed to protect valuable items by detecting motion and requiring password authentication before granting access.

The system combines an ESP8266 microcontroller, a PIR motion sensor, push buttons, LED indicators, a cloud database, and a web-based user interface.

## Technologies Used
- ESP8266 (NodeMCU)
- Arduino IDE (C++)
- HTML5
- CSS3
- JavaScript
- Firebase Realtime Database
- Firebase Hosting

## Hardware Components
- NodeMCU ESP8266 microcontroller
- PIR motion sensor
- Red LED
- Green LED
- Four push buttons
- Breadboard and connecting wires

## Main Features
- Motion detection using a PIR sensor.
- Three-digit password authentication.
- Visual indication of system status using LEDs.
- Password reset and password change functionality.
- Remote system activation and deactivation.
- Real-time monitoring through a web interface.
- Cloud database communication.

## Web Interface
The web application allows users to monitor the current system status, check motion detection, view access authorization, monitor LED states, enable or disable the system, and change the security password.

## Project Structure

- `public/index.html` – Web application structure.
- `public/style.css` – Web application styling.
- `public/app.js` – JavaScript functionality and database communication.
- `SmartSafe.ino` – ESP8266 microcontroller source code.


## Deployment
The web application is hosted using Firebase Hosting, while Firebase Realtime Database is used for storing and synchronizing system data.

## Purpose
The main goal of this project is to demonstrate how embedded systems, sensors, cloud databases, and web technologies can be integrated into a practical smart security solution.

## Firebase Realtime Database Structure
The database contains the following JSON keys:

- accessGranted
- correctPassword
- currentState
- greenLed
- motionDetected
- policeMode
- redLed
- systemEnabled

