# Bare-Metal Temperature Controller using ATmega328P

## Project Overview

This project implements a simulated temperature control system using the ATmega328P microcontroller (Arduino Uno) with bare-metal AVR programming.

The system uses a potentiometer to configure the desired temperature (setpoint), a mathematical thermal model to simulate actual temperature behaviour, an IIR low-pass filter to smooth temperature feedback, and a PI controller to calculate the required heater power.

Timer interrupts, a cooperative scheduler, PWM and UART communication are implemented using direct AVR register configuration.

**This is a software simulation project. No physical temperature sensor or heater is used.**

## Features

- Direct-register ADC configuration and sampling.
- Timer1 CTC mode with periodic interrupts.
- Interrupt handling using ISR routines.
- Safe access to shared variables using `volatile` and atomic blocks.
- Cooperative task scheduling.
- Simulated thermal plant model.
- IIR low-pass temperature filtering.
- PI-based heater power control.
- Timer2 Fast PWM using OC2B (Arduino D3).
- UART serial communication at 9600 baud.
- Interrupt-driven UART reception using an RX ring buffer.
- UART commands for setpoint configuration.
- Real-time telemetry monitoring.

## Hardware and Software

### Simulation Components

- Arduino Uno Rev3 (ATmega328P)
- Potentiometer
- LED
- 220-ohm resistor
- Wokwi Simulator

### Programming

- Embedded C / AVR C
- AVR register-level programming
- AVR-GCC toolchain
- Wokwi simulation environment

## Circuit Connections

| Component | Arduino Uno Pin |
|---|---|
| Potentiometer VCC | 5V |
| Potentiometer GND | GND |
| Potentiometer SIG | A0 |
| LED Anode (through 220Ω resistor) | D3 |
| LED Cathode | GND |

## System Architecture

1. **Setpoint Input:** The potentiometer provides an ADC input that is mapped to a desired temperature between 20°C and 80°C.
2. **ADC:** The ADC peripheral is configured using AVR registers to read the potentiometer.
3. **Thermal Model:** A mathematical model simulates the temperature response based on heater power and cooling.
4. **IIR Filter:** A first-order IIR filter smooths the simulated temperature feedback.
5. **PI Controller:** The controller calculates heater power based on the difference between the setpoint and filtered temperature.
6. **PWM:** Timer2 generates a PWM signal on D3 to represent the calculated heater power through LED brightness.
7. **UART:** Serial communication displays telemetry and accepts user commands.
8. **Scheduler:** Timer1 generates a 10 ms system tick, which supports periodic task execution.

## UART Commands

| Command | Description |
|---|---|
| `SET 20` | Set target temperature to 20°C |
| `SET 50` | Set target temperature to 50°C |
| `SET 80` | Set target temperature to 80°C |
| `SET 90` | Reject invalid setpoint |
| `POT` | Restore potentiometer-based setpoint control |

Supported setpoint range: 20°C to 80°C.

## Telemetry Monitoring

The Serial Monitor displays:

- Setpoint temperature
- Simulated actual temperature
- Filtered temperature
- Calculated heater power
- PWM output value

UART configuration: 9600 baud, 8 data bits, no parity, 1 stop bit (8N1).

## Key Embedded Concepts

- Memory-mapped AVR registers
- ADC configuration and conversion
- Timer1 CTC mode
- Interrupt Service Routines (ISR)
- `volatile` variables
- Atomic operations
- Cooperative scheduling
- IIR digital filtering
- Proportional-Integral (PI) control
- Timer2 PWM generation
- UART communication
- Circular RX buffer

## Simulation

**Wokwi Project:** https://wokwi.com/projects/482906220997675009

## Project Limitations

- Actual temperature is generated using a mathematical simulation model.
- The potentiometer controls the setpoint; it is not a temperature sensor.
- LED brightness represents heater power.
- PI controller parameters are demonstration values and have not been calibrated against a physical system.
- UART transmission currently uses polling, while UART reception uses an interrupt-driven ring buffer.

## Future Improvements

- Implement non-blocking interrupt-driven UART transmission.
- Improve PI controller tuning and anti-windup handling.
- Add temperature sensor hardware integration.
- Test the controller on a physical ATmega328P board.

## Author

**S Souparnika**

B.Tech – Electronics and Communication Engineering (AI & Cybernetics)

GitHub: [Souparnika-7120](https://github.com/Souparnika-7120)

---

This project was developed as an embedded firmware learning project to explore low-level AVR programming, peripheral configuration, real-time task scheduling and closed-loop control concepts.
