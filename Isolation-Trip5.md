# Trip5's "Budget" Audio/Power Isolation

A simplified approach that keeps the F0505S-3WR2 isolation core but uses commodity parts
for the filtering. This costs much less than the full [Kle7rx "No Compromise" builds](Isolation-Kle7x.md),
while still providing clean isolated power to the digital side and an LC-filtered rail
for the amplifier.

## I2S / PCM5102

You may use any I2S decoder and amplifier you like for this build.
It is not meant for a VS1053.

### Schematic
![image](images/isolation/Trip5_budget_isolation.png)
(made with [draw.io](https://www.drawio.com/))

### Power Isolation PCB (2x8cm)
![image](images/isolation/Trip5_budget_isolation_power.jpg)

### Audio Isolation PCB (2x8cm)
![image](images/isolation/Trip5_budget_isolation_audio.jpg)

### Parts List

| Part                               | Qty   | Purpose                                                                        | Notes |
| ---------------------------------- | :---: | ------------------------------------------------------------------------------ | ----- |
| F0505S-3WR2                        |   1   | Isolated 5V→5V DC-DC (3W, ~20pF isolation); traps ESP32 noise on digital side  | Alt: B0505S-3WR2 (budget, ~50-100pF isolation so try to avoid); same 3W/600mA |
| 100μF 10V+ electrolytic            |   1   | Input smoothing for F0505S-3WR2; cleans USB charger noise                      | Standard electrolytic is fine |
| 10μH axial inductor (0.5W/600mA)   |   2   | Inrush limiter on F0505S-3WR2 output; protects converter from 1000μF load      | ***See Below Note***|
| 100μH toroidal inductor (≥2A)      |   1   | LC filter inductor for audio rail; replaces PLY17                              | PAM8406 draws ~1.3A peak; search "100μH toroidal inductor 3A" |
| 2200μF 10V+ electrolytic (Low ESR) |   1   | Audio rail filter capacitor                                                    | Green "high frequency low ESR" type |
| 1000μF 10V+ electrolytic           |   1   | Digital rail reservoir; handles WiFi/SD current spikes                         | 470μF at a minimum (but bigger is OK too)  |
| 0.1μF ceramic (MLCC)               |   3   | High-frequency decoupling: audio rail, F0505S input, F0505S output             | X7R dielectric, marked "104" |
| EI14 600:600Ω audio transformer    |   1   | Galvanic isolation on audio signal lines; breaks ground loops                  | Any 600:600Ω or 1:1 audio transformer |
| 5V USB power supply ≥2A            |   1   | Power supply                                                                   |       |

***Note about Inrush Limiter:*** The output of the F0505S-3WR2 is 600mA but the 0.5W rating of a single axial inductor may actually only be 300mA.
If trying to use a single 4.7-10μH inductor that is not rated high enough, problems may manifest as such:

  - After 10 min of streaming + display on, touch the inductor. Warm = fine. Too hot to hold = overloaded.
  - Startup failure: F0505S-3WR2 won't start or cycles on/off so the inductor is saturated, cap looks like a short.
  - Brownouts: ESP32 resets under load - inductor's DCR climbed from overheating, voltage sagged too low.

If induction is too low (≤3.3µH), the current flows too fast, causing high-frequency audio whine and voltage ripple on the isolated 5V line.

If induction is too high (≥15µH), the current is strangled, leading to SD card read failures, display flicker, or DC-DC converter chirping/squealing due to brownouts.

Although Trip5 built with 2x 10μH 0.5W/300mA axial inductors in parallel (equivalent to 5μH / 600mA),
an alternative inductor may be axial or toroidal as long as it is rated 4.7-10μH and can handle 1W or 600mA of current.

Note that the audio inductor and power inductors in this circuit should be physically separated.
Be careful not to put them too close together. Ideally, 2 small PCBs can be used when building.

**What's cut vs the full Kle7rx builds:** No PLY17 chokes, no XRR6H ferrite beads, no LD06AJSA LED driver,
no Mean Well PSU. PAM8406 stereo module replaces two LTK5128 mono amps.
