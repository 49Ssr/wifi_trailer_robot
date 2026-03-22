WiFi-Controlled Autonomous Robot



Overview

This project is a multi-mode mobile robot built around the Arduino Uno R4 WiFi.

It supports:

\- remote control using a game controller over WiFi

\- autonomous line-following behaviour

\- diagnostic encoder testing

\- real-time telemetry visualisation on a desktop Python application



The system combines embedded programming, wireless communication, sensor integration, and desktop-side monitoring in one project.



Main Features

\- Remote control mode using UDP packets over WiFi

\- Autonomous line-following mode using digital sensors

\- Diagnostic mode for encoder pulse and RPM testing

\- Live telemetry broadcast from robot to PC

\- Desktop telemetry dashboard with graphing

\- Differential motor drive control

\- Servo-controlled lifting mechanism

\- RGB status LED control using a shift register



Repository Structure

\- arduino\_IDE\_project/

&#x20; Arduino firmware for the robot, including motor control, controller packet handling, telemetry, diagnostics, autonomous mode, and LED status logic



\- python\_controls\_and\_telemetry/

&#x20; Python tools for:

&#x20; - sending controller input to the robot

&#x20; - receiving and displaying telemetry



\- documentation/

&#x20; Schematics, diagrams, notes, and hardware documentation



\- media/

&#x20; Images and demo videos of the project



Hardware Used

\- Arduino Uno R4 WiFi

\- Differential drive robot base

\- Motor driver

\- Line sensors

\- Wheel encoders

\- Servo motor

\- Shift register for status LEDs

\- RGB LED

\- 18650 Li-ion battery pack

\- Windows laptop / PC for controller and telemetry tools



Software Used

\- Arduino IDE

\- Python 3

\- pygame

\- tkinter

\- UDP over WiFi



How the System Works

1\. Controller Input

&#x20;  A Python script reads controller input from a connected gamepad and sends control packets over UDP.



2\. RC Mode

&#x20;  The robot receives joystick and trigger data, converts that into motor drive commands, and updates the servo position.



3\. Autonomous Mode

&#x20;  The robot reads line sensors and applies steering corrections to follow a path.



4\. Diagnostic Mode

&#x20;  The robot stops normal driving behaviour and measures encoder pulses / estimated RPM for testing.



5\. Telemetry

&#x20;  The robot broadcasts wheel RPM, encoder counts, and active mode to a Python desktop telemetry window.



Networking Summary

\- Control UDP port: 4210

\- Telemetry UDP port: 4211



The controller script searches for the robot by sending a discovery message and waiting for a reply.

The telemetry script listens for telemetry packets broadcast by the robot.



Important Network Requirement

Use a 2.4 GHz hotspot or 2.4 GHz WiFi network.



This is important because many embedded WiFi boards, including Arduino WiFi hardware in student projects, often do not work properly with 5 GHz-only hotspots or mixed setups that behave inconsistently.



Recommended setup:

\- Use your laptop or PC hotspot if needed

\- Make sure the hotspot is set to 2.4 GHz, not 5 GHz

\- Connect the Arduino Uno R4 WiFi to that hotspot

\- Run the controller and telemetry scripts on the same machine or another device on the same network



If the robot is not connecting, the first thing to check is whether the hotspot/network is actually 2.4 GHz.



Typical Workflow

1\. Power the robot

2\. Ensure the robot connects to WiFi

3\. Run the telemetry script

4\. Connect the controller to the PC

5\. Run the controller sender script

6\. Confirm the robot is discovered

7\. Start testing RC mode / telemetry / autonomous mode



Firmware Setup

1\. Open the files in arduino\_IDE\_project/ inside Arduino IDE

2\. Make sure WiFi credentials are set correctly

3\. Select the correct Arduino board and COM port

4\. Upload the firmware to the Arduino Uno R4 WiFi

5\. Open Serial Monitor if you want connection/debug output



Python Setup

Install Python 3 first.



Install required package:

pip install pygame



tkinter is usually included with standard Python installations on Windows.

If telemetry\_window.py fails because tkinter is missing, install a standard Python distribution that includes tkinter.



Running the Controller Script

Command:

python python\_controls\_and\_telemetry/pygame\_cont.py



What it does:

\- detects the controller using pygame

\- reads stick and trigger values

\- applies deadzones

\- discovers the robot over UDP

\- sends control packets continuously



Running the Telemetry Script

Command:

python python\_controls\_and\_telemetry/telemetry\_window.py



What it does:

\- listens for telemetry on UDP port 4211

\- displays:

&#x20; - left RPM

&#x20; - right RPM

&#x20; - left encoder count

&#x20; - right encoder count

&#x20; - mode

\- draws a live RPM graph



Controller Notes

This project was intended to work with a game controller connected to Windows.

Depending on the controller and driver layer, Windows / pygame may expose axes differently.



Common controller issues on Windows:

\- controller not detected by pygame

\- triggers mapped to different axis numbers

\- sticks or triggers inverted

\- controller connected but giving constant drift

\- Bluetooth connection unstable

\- controller works in games but not in pygame



Things to check:

1\. Confirm Windows detects the controller

&#x20;  Open "Set up USB game controllers" or use the Windows game controller test panel.



2\. Check pygame sees the controller

&#x20;  If the script says "No controller detected", pygame is not seeing it.



3\. Trigger axis mapping may differ

&#x20;  In the controller script, trigger axes are currently defined in code.

&#x20;  Depending on your controller / driver stack, you may need to change those values.



4\. Stick drift

&#x20;  Small unwanted movement can happen due to controller drift.

&#x20;  The script includes a deadzone, but you may need to adjust it.



5\. Bluetooth vs USB

&#x20;  If behaviour is inconsistent, test with USB first before Bluetooth.



6\. Third-party controller wrappers

&#x20;  Tools like DS4Windows or Steam Input can change how controllers are presented to Windows and pygame.

&#x20;  If axes look wrong, test with:

&#x20;  - DS4Windows enabled

&#x20;  - DS4Windows disabled

&#x20;  - Steam fully closed

&#x20;  depending on your setup



7\. Trigger values look wrong

&#x20;  Some controllers report triggers as:

&#x20;  - separate 0 to 1 values

&#x20;  - shared axis values

&#x20;  - -1 to 1 values

&#x20;  If throttle seems broken, axis mapping is one of the first places to investigate.



WiFi and Discovery Troubleshooting

Problem: controller script keeps searching and never finds the robot

Check:

\- robot is powered

\- WiFi credentials are correct

\- robot has actually connected to the network

\- PC and robot are on the same network

\- hotspot is 2.4 GHz

\- firewall is not blocking UDP traffic

\- controller script is using the correct UDP port



Problem: robot connects to WiFi sometimes, fails other times

Check:

\- hotspot band (2.4 GHz only)

\- SSID and password spelling

\- signal strength

\- whether the hotspot was turned on after the robot started trying to connect



Problem: telemetry window shows nothing

Check:

\- telemetry script is running before or during robot operation

\- firewall is not blocking UDP port 4211

\- robot is connected and broadcasting

\- controller/robot network is the same one the PC is listening on



Problem: telemetry window opens but values do not update

Check:

\- robot is actually in a mode that is running telemetry updates

\- encoders are connected properly

\- UDP broadcast is reaching the PC

\- no typo or mismatch in ports



Motor / Driving Troubleshooting

Problem: robot does not move

Check:

\- battery connected and charged

\- motor driver power connected

\- motor pins wired correctly

\- mode is correct

\- controller packets are being received

\- failsafe is not stopping motors due to lost packets



Problem: robot moves in the wrong direction

Check:

\- left/right motor polarity

\- forward/reverse motor pin wiring

\- sign of throttle / steer mixing in code



Problem: steering is reversed

Check:

\- left and right motor wiring

\- steer input sign

\- controller axis inversion



Problem: robot only twitches or barely moves

Check:

\- battery voltage under load

\- motor speed cap in code

\- PWM thresholds / minimum drive values

\- mechanical friction

\- motor driver current capability



Servo Troubleshooting

Problem: servo does not move

Check:

\- servo signal wire is on the correct pin

\- servo has adequate power

\- common ground is shared

\- servo pulse range is suitable for that servo



Problem: servo jitters

Check:

\- unstable power supply

\- noisy wiring

\- rapid input fluctuations from controller

\- mechanical binding



Line Sensor / Autonomous Mode Troubleshooting

Problem: autonomous mode does not follow the line correctly

Check:

\- left / middle / right sensor pins match the real wiring

\- sensor logic level matches the code assumption

\- sensor height and alignment

\- line contrast with surface

\- ambient lighting conditions



Problem: robot steers the wrong way in autonomous mode

Check:

\- left and right sensor wiring

\- motor direction wiring

\- steering sign in code



Encoder / Telemetry Troubleshooting

Problem: RPM values are too low, too high, or inconsistent

Check:

\- counts per revolution value

\- encoder wiring

\- whether the code is counting one channel or both

\- update interval

\- mechanical slippage



Problem: counts increase on one wheel only

Check:

\- encoder channel wiring

\- sensor alignment

\- interrupt / polling logic if modified



Status LED Notes

The RGB status LED is driven through a shift register.

The exact visible LED behaviour depends on the code mapping and the physical wiring.

If colours do not match expected status, verify:

\- data / clock / latch wiring

\- LED channel mapping

\- resistor placement

\- common cathode / common anode wiring assumptions



Safety and Practical Notes

\- Do not test motors at full speed while the robot is lifted awkwardly or unsecured

\- Remove wheels from the ground for initial motor and controller direction testing

\- Be careful with Li-ion battery wiring and polarity

\- Avoid short circuits when adjusting breadboard or jumper wires

\- Check for loose grounds first when behaviour seems random



Known Project Limitations

\- Controller mapping may need adjustment depending on the Windows driver setup

\- WiFi behaviour depends on a stable 2.4 GHz network

\- Telemetry uses UDP, so packets are lightweight but not guaranteed

\- RPM estimation depends on encoder configuration and tuning values



Suggested Future Improvements

\- Web-based telemetry dashboard

\- Configurable controller mapping

\- Better automatic network diagnostics

\- Logging and replay of telemetry

\- Obstacle detection

\- Improved closed-loop motor control

\- Cleaner configuration management for pins and tuning constants



What This Project Demonstrates

\- Embedded systems programming

\- Arduino C++ modular design

\- UDP networking

\- Python desktop tooling

\- sensor integration

\- telemetry and debugging workflows

\- practical robotics system integration



Author:

Computer Engineering Student

Queen’s University Belfast

