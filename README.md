# Bluetooth-Controlled Arduino Robot | TME 441

**AA Team 2 — Nestor Castro, Isaac Waithaka, and Mark Medina**  
University of Washington Tacoma | TME 441 Mechatronics | Fall 2026  
Instructor: Dr. Matthew Ford

## 1. Project overview

For this extra labor assignment, our team added Bluetooth communication to the two-wheel robot developed during our previous milestones. Our goal was to control the robot remotely and upload new Arduino sketches without having to reconnect a USB cable every time we wanted to make a change.

We used an HC-05 Bluetooth module connected to an Arduino Mega 2560. The robot can receive driving commands from a laptop or an Android phone, send motor speed information back to the user, and receive new code wirelessly from a laptop. We also reused the encoder-based motor controller and feedforward model developed during Milestone 1.

<h3>Robot Assembly</h3>

<p align="center">
  <img src="imgs/robot_readme_images/imgs/robot_top_view.jpg" width="600">
  <br>
  <em>Figure 1. Top view of the assembled robot.</em>
</p>

<p align="center">
  <img src="imgs/robot_readme_images/imgs/robot_side_view.jpg" width="500">
  <br>
  <em>Figure 2. Side view showing the robot chassis and lifting mechanism.</em>
</p>

<p align="center">
  <img src="imgs/robot_readme_images/imgs/robot_front_view.jpg" width="400">
  <br>
  <em>Figure 3. Front view of the completed robot.</em>
</p>

For step-by-step installation, pairing, driving and wireless upload instructions, see [INSTRUCTIONS.md](INSTRUCTIONS.md).

## 2. How Bluetooth communication works

Bluetooth allows nearby devices to exchange data wirelessly. The HC-05 uses Bluetooth Classic and the Serial Port Profile (SPP) to provide a wireless serial connection. Instead of connecting a laptop to the Arduino with a USB cable, we can send serial data through the HC-05.

The module receives Bluetooth data and passes it to the Arduino through UART (Universal Asynchronous Receiver/Transmitter). UART uses a transmit line (TX), a receive line (RX), and a shared ground. Both devices must use compatible serial settings. In our project, the communication rate is **115200 baud**, which also matches the upload rate used by the Mega bootloader in our setup.

For example, when the user sends `f`, the HC-05 passes that character to the Arduino. The program recognizes it as a forward command and sets both wheels to a positive target speed. The Arduino can also transmit measured wheel speeds back through the same connection.

```mermaid
flowchart TD
    A[Laptop or Android phone] <-->|Bluetooth Classic / SPP| B[HC-05]
    B <-->|UART: 115200 baud| C[Arduino Mega 2560]
    C --> D[Command processing and safety timers]
    D --> E[Feedforward and feedback controller]
    E --> F[Motor driver]
    F --> G[Left and right motors]
    G --> H[Wheel encoders]
    H --> E
    B -->|STATE signal| I[Reset circuit]
    I -->|Reset pulse| C
```

*Figure 2. System architecture showing the communication path, motor control and reset circuit. Only one Bluetooth host connects at a time.*

## 3. Hardware and electrical connections

| Component | Purpose |
| --- | --- |
| Arduino Mega 2560 | Receives commands and runs the motor controller |
| HC-05 six-pin Bluetooth breakout | Provides wireless serial communication |
| Two DC gear motors and motor driver | Drive and turn the robot |
| Wheel encoders | Measure wheel motion and speed |
| Battery pack | Powers the robot without USB |
| Two 1 kΩ resistors and one 2 kΩ resistor | Voltage divider and transistor base connection |
| 10 kΩ resistor, 100 nF capacitor, NPN transistor (UTC 2N3904L) | Automatic reset circuit |
| Jumper wires | Electrical connections |

### HC-05 wiring

| HC-05 pin | Arduino connection |
| --- | --- |
| VCC | 5V (for the breakout board used by our team) |
| GND | GND |
| TXD | Pin 0 (RX0), through a removable wire |
| RXD | Pin 1 (TX0), through a voltage divider |
| STATE | RESET through the transistor reset circuit |
| EN | Not connected during normal operation |

<h3>HC-05 Bluetooth Module</h3>

<p align="center">
  <img src="imgs/robot_readme_images/imgs/hc05_bluetooth_module.jpg" width="350">
</p>

<p align="center">
  <em>Figure 4. HC-05 Bluetooth module and its electrical connections.</em>
</p>
### Why a voltage divider is needed

The Mega transmits 5 V logic, while the HC-05 RX input uses approximately 3.3 V logic. We used a 1 kΩ resistor from Mega TX0 to HC-05 RXD and a 2 kΩ resistor from RXD to ground. The divider output is:

<p align="center">
  <strong>V<sub>RX</sub> = 5 × (2 / (1 + 2)) ≈ 3.33 V</strong>
</p>

The HC-05 TXD signal connects to the Mega RX0 pin. The two devices share a common ground.

### Why the reset circuit is needed

Wireless driving and wireless programming are two different functions. Driving sends characters to the running sketch. Programming requires the Arduino bootloader to receive a new sketch shortly after a reset.

Our circuit uses the HC-05 STATE signal to trigger a short reset pulse when a Bluetooth connection is established. A 100 nF capacitor connects STATE to a junction with a 10 kΩ resistor to ground and a 1 kΩ resistor to the NPN transistor base. The emitter connects to ground and the collector connects to Arduino RESET. The transistor pulls RESET low briefly, allowing the bootloader to start.

The team's initial capacitor-only approach did not pull RESET low enough reliably, so the transistor circuit was used instead. This also means connecting by Bluetooth can restart the running sketch.

Pins 0 and 1 are shared with the USB serial interface. When uploading through USB, disconnect the HC-05 TXD wire from pin 0 to avoid interference, and reconnect it afterward for Bluetooth operation.

<h3>Breadboard Wiring</h3>

<p align="center">
  <img src="imgs/robot_readme_images/imgs/breadboard_circuit_detail_01.jpg" width="400">
  <img src="imgs/robot_readme_images/imgs/breadboard_circuit_detail_02.jpg" width="400">
  <br>
  <em>Figures 5–6. Close-up photographs of the breadboard wiring.</em>
</p>

<p align="center">
  <img src="imgs/robot_readme_images/imgs/breadboard_circuit_detail_03.jpg" width="400">
  <br>
  <em>Figure 7. Additional view of the circuit connections.</em>
</p>

## 4. Software organization

| File | Description |
| --- | --- |
| [README.md](README.md) | Project overview and technical explanation |
| [INSTRUCTIONS.md](INSTRUCTIONS.md) | Detailed setup and operating guide |
| `hc05_rc_drive.ino` | Receives commands, manages motion, checks timeouts and reports status |
| `motorcontrol.h` | Motor pins, encoder readings, PWM, feedforward and feedback control |
| `imgs/` | Project photographs and diagrams |

The two source files must be in the same Arduino sketch folder. The sketch also requires the Encoder library by Paul Stoffregen.

### Main program

The program initializes serial communication and the motor output pins, prints a READY message, and then repeats four operations:

```cpp
while (true) {
  readKeys();
  stopWhenRunEnds();
  driveCurrentMotion();
  printStatusOrReady();
}
```

| Function | Role |
| --- | --- |
| `readKeys()` / `handleKey()` | Read incoming characters, convert them to lowercase, and interpret valid commands |
| `startMotion()` | Select the new movement and reset the controller memory |
| `stopWhenRunEnds()` | Check the time since the last driving command |
| `driveCurrentMotion()` / `driveTurn()` | Set wheel speed targets and check turn completion |
| `stopMotors()` | Apply electronic braking to both motors |
| `printStatusOrReady()` | Report wheel speeds while moving every 200 ms, or print READY every 5 s while stopped |

The program does not wait inside a distance-driving or turning function until a movement finishes. Instead, it checks commands and updates movement repeatedly, allowing a new command or stop request to be processed during motion.

## 5. Driving the robot

Commands can be sent through the laptop Serial Monitor on the Bluetooth outgoing COM port or through the Arduino Bluetooth Control Android app.

| Command | Robot response |
| --- | --- |
| `f` | Forward |
| `b` | Backward |
| `l` | Nominal 90° left turn in place |
| `r` | Nominal 90° right turn in place |
| `x` | Stop and brake |
| `1` | Slow straight speed: 800 ticks/s |
| `2` | Normal straight speed: 1500 ticks/s (default) |
| `3` | Fast straight speed: 2000 ticks/s |

Using our wheel diameter of 8 cm and calibration of 1632.7 counts per revolution, the three straight speed targets correspond to approximately 12.3, 23.1 and 30.8 cm/s. These are calculated targets, not measured test results. Turns use a separate calibrated target of 1000 ticks/s.

### Tap versus hold

A single forward or backward command starts a tap drive. The robot keeps moving until a stop or different driving command arrives, or 10 seconds pass without another driving command. The app can be configured to repeat a character approximately every 100 ms while an arrow is held. If the same straight-driving character arrives less than 300 ms after the previous driving character, the sketch recognizes a held command. Once the repeat stream stops, the robot brakes after approximately 300 ms.

```text
Tap:   f -------------------------- x or 10 s timeout
Hold:  f  f  f  f  f  f ---300 ms--- STOP
       |--100 ms--| (nominal repeat interval)
```

Repeated left or right commands do not extend an individual 90° turn beyond its encoder target. A new turn can start when the previous turn has stopped and another command arrives.

<!-- FIGURE 5: Add a screenshot of the configured phone app as imgs/fig5_phone.jpg.
![Android Bluetooth driving interface](imgs/fig5_phone.jpg)
-->

## 6. Motor speed and turning control

The Bluetooth commands determine what movement is requested. The motor control library determines how much PWM to send to each motor. The encoder readings provide actual wheel speed, which is compared with the requested speed every 20 ms (approximately 50 Hz during movement).

Our controller combines feedforward with feedback. The feedforward model estimates the PWM needed for a desired speed, and the feedback controller corrects the remaining error.

<p align="center">
  <strong>PWM<sub>FF</sub> = sgn(v<sub>d</sub>) × (K<sub>S</sub> + K<sub>V</sub> × |v<sub>d</sub>|)</strong>
</p>

For requested speed magnitudes below 20 ticks/s, feedforward is set to zero.

| Parameter | Left motor | Right motor |
| --- | ---: | ---: |
| Deadband offset, $K_S$ | 58.6 | 54.7 |
| Speed coefficient, $K_V$ | 0.0820 | 0.0859 |
| Model fit, $R^2$ (Milestone 1 characterization) | 0.974 | 0.969 |

The feedback gains used with feedforward enabled are $K_P=0.15$, $K_I=0.0004$, and $K_D=0$. Although the library is named as a PID controller, its current configuration effectively uses PI feedback because the derivative gain is zero. The integral in the code accumulates error using time in milliseconds.

The final command is the sum of feedforward and feedback, limited to the signed PWM range of -255 to 255. The sign sets motor direction and the magnitude sets PWM duty cycle.

### Turning in place

To turn left, the left wheel moves backward and the right wheel moves forward. For a right turn, the directions are reversed. The program estimates wheel travel using the effective track width of 17.2 cm:

<p align="center">
  <strong>s = (90 / 360) × π × 17.2 = 13.51 cm</strong>
</p>

<p align="center">
  <strong>N = (1632.7 / (π × 8)) × 13.51 ≈ 878 counts</strong>
</p>

The code subtracts 60 counts from the calculated target to compensate for continued motion after braking, giving a braking threshold of 817 counts after integer truncation. The actual turning accuracy depends on the calibration, floor surface, and robot dynamics.

## 7. Wireless code upload and serial monitoring

The HC-05 allows the laptop to communicate with the Arduino over its Bluetooth serial port. Our configuration uses 115200 baud and the STATE-triggered reset circuit described above. The reset pulse enables the bootloader to receive a new program through the UART connection.

The full procedure is provided in [INSTRUCTIONS.md](INSTRUCTIONS.md). To verify that a wireless upload succeeded, change `SKETCH_VERSION` in the sketch (for example, from `rc3` to `rc4`), upload through the Bluetooth COM port with the USB cable disconnected, and check that the new version appears in the READY message.

<!-- FIGURE 6: Add actual Arduino IDE upload-success and READY version screenshots as imgs/fig6_upload.png.
![Wireless upload verification](imgs/fig6_upload.png)
-->

## 8. Safety features and limitations

- The `x` command stops and electronically brakes both motors.
- A recognized held straight drive times out approximately 300 ms after its last command. A tap drive has a 10-second timeout after its last driving command; this is not an immediate disconnect detector.
- At normal speed, a 10-second tap can travel approximately 2.3 m before braking, farther than our 1.5 m arena. Test with wheels lifted first and keep a physical power cutoff accessible.
- A single command that never becomes a recognized hold can continue under the longer tap timeout. Do not rely on the shorter timeout in every disconnect scenario.
- Only one Bluetooth host should connect at a time. The Android app is used for driving, while laptop uploads use the Arduino IDE.
- Bluetooth range and turn accuracy depend on operating conditions. No measured range is claimed here.

## 9. Testing and demonstration

The following table is a verification plan for the final lab demonstration. Record actual observations and replace the pending entries after testing. Do not report a test as passed until it has been observed.

| Test | Expected behavior | Observed result |
| --- | --- | --- |
| Laptop connection, USB disconnected | READY message received over Bluetooth | Pending documentation |
| Phone connection and driving | Robot responds to app commands | Pending documentation |
| Forward and reverse | Both wheels move in requested direction | Pending documentation |
| Left and right turns | Approximately 90° in requested direction | Pending measurement |
| Speed selection | Three distinct straight speed targets | Pending documentation |
| Stop command | Both motors brake | Pending documentation |
| Held-command release | Robot brakes after about 300 ms of command silence | Pending measurement |
| Tap timeout | Robot brakes after about 10 s of command silence | Pending measurement |
| Wireless upload | Successful upload and changed READY version with USB disconnected | Pending documentation |

<!-- FIGURE 7: Add a demonstration photo or link to a short video showing the robot being driven without USB.
![Remote driving demonstration](imgs/fig7_demo.jpg)
-->

## 10. Conclusion

Adding the HC-05 provides a way to operate and reprogram our existing robot wirelessly. The project combines Bluetooth serial communication, automatic reset circuitry, command processing, and the encoder-based motor control from our earlier milestones. Separating the driving commands from the motor controller also makes the code easier to modify and reuse in future projects. The final demonstration results should be added above to document how well the implemented system meets the assignment requirements.

## Credits and team contributions

- **Nestor Castro:** README and project documentation.
- **Isaac Waithaka:** Bluetooth driving code and software implementation.
- **Mark Medina:** Step-by-step setup and operating instructions.
- **Dr. Matthew Ford:** Original motor control library (2024.1), adapted by AA Team 2 to include feedforward and revised feedback gains.
- **Paul Stoffregen:** Encoder library.
- **broxcode:** Arduino Bluetooth Control Android app.
