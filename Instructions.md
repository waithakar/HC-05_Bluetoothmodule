# Setting Up and Driving the HC-05 RC Car

Welcome! This guide gets your robot from the bench to driving over Bluetooth. Along the way you'll do the first upload, pair the HC-05, find the right COM port, read the Serial Monitor wirelessly, drive from your laptop and your phone, and finally upload new code with no cable at all.

You will only need to do the whole process once. It takes about 30 minutes. After that, you'll only need Parts 5 to 9.

If you want to know what the project is or how it's wired, please refer to [README](README.md).

## What you'll need

1. The robot, with the HC-05 wired up as shown in README.md, and a charged battery.
2. A Windows laptop with Bluetooth and the Arduino IDE 2.
3. A USB cable for the Mega. You only need it for the very first upload.
4. If you would like to control the robot from your phone you will need an Android phone with **Arduino Bluetooth Control** (by broxcode). Sorry, this is not compatible with iphones.
5. The team's HC-05 PIN. It's a 4-digit number (not the default 1234), so ask a teammate.

## Part 1: Install the software

1. Install the **Arduino IDE 2** from arduino.cc.
2. Open the IDE, go to **Tools > Manage Libraries**, and search for **Encoder**. Install the one by **Paul Stoffregen**.
3. Grab the code. You can clone this repo, or click **Code > Download ZIP** on GitHub and unzip it.
4. Open `hc05_rc_drive/hc05_rc_drive.ino`. The IDE will open `motorcontrol.h` next to it as a second tab.
5. Choose your board: **Tools > Board > Arduino AVR Boards > Arduino Mega or Mega 2560**, then **Tools > Processor > ATmega2560 (Mega 2560)**.

> **Easy mistake to make:** the board list also includes an **"Arduino BT"**. It sounds perfect, but it's an old board with Bluetooth built in, not a way to upload over Bluetooth. If you pick it, every upload will fail. The board is *always* **Arduino Mega or Mega 2560**. Only the port changes between USB and Bluetooth.

6. Click the check mark (**Verify**). You should see a line starting with `Sketch uses` and one that says `Maximum is 253952 bytes`. If the maximum says 28672 instead, the wrong board is selected.

![Fig. 6: The Arduino IDE with Tools > Board > Arduino AVR Boards open and Arduino Mega or Mega 2560 highlighted](imgs/fig6_board_menu.png)

## Part 2: Your first upload (USB cable)

You only do this once. It puts `hc05_rc_drive` on the robot so it's ready before Bluetooth enters the picture. Every upload after this one can go over Bluetooth (Part 9).

1. **Unplug the HC-05's TXD wire from Mega pin 0.** Leave the other end attached to the HC-05. The HC-05 holds pin 0 high, which blocks the USB chip while it's plugged in.
2. Connect the USB cable to the Mega and your laptop.
3. Go to **Tools > Port** and pick the one labeled **Arduino Mega or Mega 2560**.
4. Click **Upload** (the right arrow).
5. Wait for **Done uploading** at the bottom of the window.
6. **Plug the TXD wire back into pin 0.**
7. Unplug the USB cable and switch on the robot's battery.

**Quick check:** the HC-05's LED should blink fast, several times a second. That means it's powered up and waiting for someone to connect.

## Part 3: Pair the HC-05 with your laptop

You only need to do this once per laptop.

1. Make sure the robot's battery is on and the HC-05 is blinking fast. Keep your laptop within a meter or two.
2. Open **Windows Settings > Bluetooth & devices** and check that **Bluetooth** is **On**.
3. Click **Add device**, then **Bluetooth**.
4. Give it up to 30 seconds. Our module appears as **H-C-2010-06-01**. A brand-new module would show up as **HC-05**, and one with no name looks like a number such as `98:D3:...`.
5. Click it and enter the team PIN.
6. Windows will show it as **Paired**, and later as **Not connected**. Don't worry, that's normal. The HC-05 only connects while a program has its port open.

**Can't find it?** Press **Windows key + R**, type `devicepairingwizard`, and hit Enter. This older pairing window shows every nearby device and often finds the HC-05 when Settings can't.

![Fig. 7: The Windows Add a device window with H-C-2010-06-01 in the list](imgs/fig7_pairing.png)

## Part 4: Find the right COM port

Here's a quirk: Windows creates **two** COM ports for the HC-05, and only one of them works for us.

1. Go to **Settings > Bluetooth & devices > Devices**.
2. Scroll down and click **More Bluetooth settings**.
3. Open the **COM Ports** tab.
4. Find the two lines for the HC-05 and write down the number on the one marked **Outgoing**.

| Direction | Use it? | Why |
|---|---|---|
| **Outgoing** | **Yes** | The laptop starts the connection, which is exactly what the IDE and Serial Monitor do |
| Incoming | No | It waits for the HC-05 to call the laptop, and that never happens |

On Isaac's laptop the Outgoing port is **COM12**. Yours will probably be a different number.

**Tab looks empty?** Click **Add...**, choose **Outgoing**, click **Browse**, pick the HC-05, then click **OK** twice.

![Fig. 8: The Bluetooth Settings window on the COM Ports tab with the HC-05's Outgoing line highlighted](imgs/fig8_com_ports_tab.png)

### Telling the ports apart in the Arduino IDE

**Tools > Port** can show a bunch of ports. Here's how to read the list:

| What you see | What it is |
|---|---|
| `COMx (Arduino Mega or Mega 2560)` | The USB cable |
| `COMx` with no board name (often two of them) | The HC-05's Bluetooth ports. Pick the number you wrote down as **Outgoing** |
| Earbuds, headphones or speakers | Other Bluetooth devices. Ignore them |

Device Manager (under **Ports (COM & LPT)**) lists both HC-05 ports as "Standard Serial over Bluetooth link", but it won't tell you which is Outgoing. The COM Ports tab is the place for that.

![Fig. 9: The Arduino IDE Tools > Port menu with the Bluetooth Outgoing port checked](imgs/fig9_port_menu.png)

## Part 5: Open the Serial Monitor over Bluetooth

This is the fun part: you're about to talk to your robot without a cable.

1. Have the robot's battery on, the USB cable unplugged, and the HC-05 blinking fast.
2. **Close the phone app** if it's connected. The HC-05 can only talk to one device at a time.
3. In the IDE, set **Tools > Port** to your **Outgoing** COM port.
4. Open the Serial Monitor with **Tools > Serial Monitor**, or click the magnifying glass at the top right.
5. Set the speed box at the bottom right to **115200 baud**. The line ending can be anything, since the robot ignores it.
6. Wait 2 to 5 seconds. The HC-05's LED will change to **two quick blinks, then a pause**. You're connected!
7. The robot restarts as you connect (that's the reset circuit doing its job) and immediately prints:

```
READY rc3  f b: tap to drive, hold to drive while held; l r turn; x stop; 1 2 3 speed
```

8. While the robot sits still, it repeats that line every 5 seconds. If you can see it, the whole chain is working: laptop, Bluetooth, HC-05, Mega, and sketch.

A small technicality: the baud box doesn't actually matter on a Bluetooth port, because the HC-05 and the Mega already agree on 115200. Setting it to 115200 anyway means the same setting works over USB too.

![Fig. 10: The Serial Monitor showing READY rc3 lines, the COM port in the message box, and 115200 baud](imgs/fig10_serial_monitor_ready.png)

### What the robot says, and what it means

| Message | When you'll see it | What it means |
|---|---|---|
| `READY rc3  f b: tap to drive, ...` | When you connect, then every 5 s while stopped | Connected and waiting for a key |
| `GO forward` (or `back`, `left`, `right`) | Right after a driving key | A new motion has started |
| `HOLD (stops when you let go)` | While you hold an arrow in the phone app | Keys are repeating fast, so it counts as a hold |
| `time:15234, v_l:1500, v_r:1450` | Every 200 ms while moving | `time` is ms since the robot started. `v_l` and `v_r` are the measured left and right wheel speeds in ticks/s |
| `SPEED 800` (or `1500`, `2000`) | After pressing `1`, `2` or `3` | The new speed for straight drives |
| `STOP (x)` | After `x` | You stopped it |
| `STOP (let go)` | 0.3 s after you release a held arrow | The hold ended |
| `STOP (turn done)` | At the end of a 90° turn | The turn finished |
| `STOP (time limit)` | 10 s after a tap drive's last key | The tap drive ran out of time |

Wheel speeds come in steps of 50 (1450, 1500, 1550, and so on). That's normal. The speed is measured from encoder counts every 20 ms, and one count in 20 ms works out to 50 ticks/s.

## Part 6: Who's connected?

The HC-05's LED tells you most of what you need to know:

| HC-05 LED | What it means |
|---|---|
| Fast blinking, several times a second | On and waiting. Nothing is connected |
| Two quick blinks, then a pause | Connected to the laptop or the phone |
| Slow blinking, about 2 s on and 2 s off | AT setup mode, so Bluetooth is off. Switch the robot off and on again *without* pressing the HC-05 button |
| Off | No power. Check the battery switch and the HC-05's 5V and GND wires |

The LED can't tell you *which* device is connected, but these clues can:

| Connected device | How you can tell |
|---|---|
| **Laptop** | The Serial Monitor shows `READY rc3` lines, and its message box names your COM port |
| **Phone** | The app shows the HC-05 as connected, and its Terminal shows the `READY rc3` lines |
| **Nothing** | The LED blinks fast, and the Serial Monitor shows nothing new |

**One at a time, please.** If the phone is connected and you open the Serial Monitor, the laptop won't get through. The monitor stays empty, or the IDE complains it can't open the port. Close one before you use the other:

1. **Laptop to phone:** close the Serial Monitor tab (the X next to its name), wait for the fast blink, then connect in the app.
2. **Phone to laptop:** disconnect in the app, wait for the fast blink, then open the Serial Monitor.

**Connecting restarts the robot.** Every time a device connects, the reset circuit restarts the Mega and it starts over at `READY`. So connect first, then drive. If you ever need to connect mid-run without a restart, unplug the wire from the transistor's C leg at the Mega's RESET pin. Just remember to plug it back in before your next upload.

## Part 7: Drive from the laptop

With the Serial Monitor connected (Part 5), click the message box at the top, type a key, and press **Enter**.

1. For your first try, lift the wheels off the ground.
2. Type `f` and press Enter. The wheels turn forward and data lines start scrolling by.
3. Type `x` and press Enter. They stop.
4. Type `l` and press Enter. The robot turns 90° left and stops on its own.
5. Before your next `f` or `b`, type `1` for slow, `2` for normal, or `3` for fast.

From the laptop, every key is a **tap**, because each Enter sends exactly one key. So `f` keeps driving until you send `x`, send another driving key, or 10 s pass. Sending `f` again before then restarts the 10 s.

Here's what a short session looks like (your numbers will differ):

```
READY rc3  f b: tap to drive, hold to drive while held; l r turn; x stop; 1 2 3 speed
SPEED 800
GO forward
time:21530, v_l:750, v_r:800
time:21730, v_l:800, v_r:800
time:21930, v_l:800, v_r:850
STOP (x)
GO left
time:23410, v_l:-1000, v_r:1000
time:23610, v_l:-1000, v_r:950
time:23810, v_l:-950, v_r:1000
STOP (turn done)
```

## Part 8: Drive from your phone

### Pair the phone (once)

1. **Close the Serial Monitor on the laptop** so the HC-05 is free.
2. On your phone, open **Settings > Connections > Bluetooth** and scan. (That's the path on a Samsung. Other phones have the same idea in a slightly different place.)
3. Tap **H-C-2010-06-01** and enter the team PIN.

### Set up Arduino Bluetooth Control

1. Open the app and pick the HC-05 from its device list.
2. Open **Terminal** first. Within a few seconds you should see `READY rc3`, which is your proof that the connection works.
3. Go back and open the **Controller** (the arrow keys).
4. Open the controller's **settings** (the gear icon) and set each button:

| Button | Sends |
|---|---|
| Up | `f` |
| Down | `b` |
| Left | `l` |
| Right | `r` |
| Center or stop button | `x` |

5. If there's a setting for repeating keys while held (it might be called repeat, continuous, or sensitivity), set it to about **100 ms**. Holding to drive depends on it.
6. For speed, send `1`, `2` or `3` from **Terminal**, or set up three buttons in the app's **Buttons** tool.

Setting names vary a bit between app versions. What matters is that each arrow sends one letter, and keeps sending it while you hold it down.

![Fig. 11: The app's controller settings with the arrows set to f, b, l, r and stop set to x](imgs/fig11_app_settings.png)

![Fig. 12: The app connected to the HC-05, showing the Terminal with READY rc3 or the arrow keys screen with its connected indicator](imgs/fig12_app_connected.png)

### Driving

1. **Hold Up.** The robot drives forward and keeps going as long as you hold.
2. **Let go.** It stops within about 0.3 s.
3. **Tap Left or Right.** It turns 90° in place and stops. Tap again for another 90°.
4. **Quick tap on Up?** That counts as a tap, just like on the laptop. The robot keeps driving until `x`, another key, or 10 s. Keep your stop button handy!

If the robot only twitches when you hold Up and then stops, the app isn't repeating the key fast enough. Revisit the repeat setting in step 5 above.

## Part 9: Upload new code over Bluetooth

This is the payoff: no cable, and no hands on the robot.

1. **Disconnect the phone app.**
2. Make sure the robot's battery is on, the HC-05 is blinking fast, and the TXD wire is **on** pin 0.
3. Set **Tools > Port** to your **Outgoing** COM port. The board stays **Arduino Mega or Mega 2560**.
4. Optional, but handy: change `SKETCH_VERSION` (for example to `"rc4"`). After the upload, the new name in the `READY` line proves your code made it.
5. Click **Upload** and leave the robot alone while it works.

You can follow along with the HC-05's LED:

| What the IDE is doing | HC-05 LED |
|---|---|
| Compiling | Fast blinking (the IDE closed the Serial Monitor) |
| Uploading | Two quick blinks, then a pause (the reset circuit restarts the Mega here) |
| Done | Fast blinking again |

The Output panel should finish with lines like these:

```
AVR device initialized and ready to accept instructions
Device signature = 1E 98 01 (ATmega2560)
Writing | ################################################## | 100%
Avrdude done.  Thank you.
```

Then the IDE shows **Done uploading**. Once the Serial Monitor reconnects (reopen it if it doesn't), the `READY` line will show your new version name. Nice work!

![Fig. 13: The IDE Output panel after a Bluetooth upload, showing AVR device initialized, the Writing bar at 100%, and Done uploading](imgs/fig13_upload_output.png)

## Part 10: Uploading by USB later

Bluetooth is the everyday way now, but USB still works as a backup:

1. Unplug the TXD wire from pin 0.
2. Plug in the USB cable and pick the port labeled **Arduino Mega or Mega 2560**.
3. Upload.
4. Plug the TXD wire back in.

## Troubleshooting

Something not working? Check here first.

| Problem | Likely cause | Fix |
|---|---|---|
| HC-05 blinks slowly (2 s on, 2 s off) | It started in AT setup mode | Switch the robot off and on without pressing the HC-05 button, and make sure nothing is wired to EN |
| HC-05 doesn't show up when pairing | Windows hides some devices | Use `devicepairingwizard` (Windows key + R). Also turn off Bluetooth on any phones that paired with it before |
| Pairing fails | Wrong PIN | Use the team PIN. Remove the failed device from Windows and pair again |
| Serial Monitor shows scrambled characters | The HC-05 and the sketch disagree on speed | The sketch uses 115200. Ask Isaac to check the HC-05's speed setting |
| Serial Monitor stays empty | Wrong port, or the phone is connected | Use the **Outgoing** port, disconnect the phone, then close and reopen the Serial Monitor |
| A junk line appears right when you connect | Completely normal | Ignore it as long as the lines after it are clean |
| Upload says `Maximum is 28672 bytes` and `not in sync` | The board is set to Arduino BT | Pick **Arduino Mega or Mega 2560** |
| Bluetooth upload ends with `timeout` lines | The reset didn't happen in time | Check the reset circuit wiring and the transistor legs (README Fig. 5), then try again |
| USB upload fails | The TXD wire is still on pin 0 | Unplug it for USB uploads |
| Robot restarts whenever you connect | Normal | That's the reset circuit. Connect first, then drive |
| Wheels turn weakly or not at all | Running on USB power | Switch on the battery |
| Holding an arrow only makes the robot twitch | The app isn't repeating the key | Set the app's repeat to about 100 ms |

## If you ever replace the HC-05

A new module needs three settings before it'll work with this robot. You set them once, in the HC-05's AT command mode. To get there, hold its button while powering it up. The LED blinks slowly, and the module talks at 38400 baud in this mode.

| Command | What it sets |
|---|---|
| `AT+UART=115200,0,0` | Speed 115200, the only speed the Mega accepts code at |
| `AT+ROLE=0` | Makes it wait for the laptop or phone to connect |
| `AT+PSWD=xxxx` | The PIN (on some modules you'll need to type it as `AT+PSWD="xxxx"`) |

Ask Isaac for the setup sketch that sends these commands for you.
