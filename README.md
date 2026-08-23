
# Signal Processing (Time Domain)-STM32

This project implements timer-triggered ADC acquisition on an STM32 microcontroller, followed by time-domain signal analysis and data transmission using RTOS tasks.

The system acquires analog input signals, processes them in a timer-synchronized, block-based manner, and extracts key signal parameters.Results are transmitted to a PC via TCP/IP and UART for monitoring and visualization.


## Sampling Overview
- **Sampling Method:**

ADC conversions are triggered by a hardware timer to ensure deterministic sampling intervals and minimize software-induced timing jitter.
According to the Nyquist criterion, the maximum detectable input signal frequency is **5 kHz**, based on the configured sampling rate.


## Measured Signal Parameters
The system calculates the following parameters from sampled waveforms:
- Signal frequency
- Maximum voltage
- Minimum voltage
- Peak-to-peak voltage
- Duty cycle
- Rise time
- Fall time

## Data Processing
Raw ADC samples are acquired via DMA and processed in the time domain.
To improve measurement accuracy, linear interpolation is used for time-domain feature extraction.

## Communication Interfaces
- **TCP/IP:** Streams ADC frames from the STM32 to a PC through the W5500 Ethernet controller for visualization and analysis.
- **UART:** Transmits calculated signal parameters for monitoring, debugging, and logging.

## System Architecture 
The project is built on **FreeRTOS**, separating acquisition, processing, and communication tasks to achieve reliable real-time performance.

## Key Features
- Deterministic ADC sampling with hardware timer triggering
- Low CPU overhead due to DMA-based data acquisition
- Timer-synchronized, block-based signal analysis
- TCP/IP streaming for PC-side visualization
- UART-based telemetry for debugging and monitoring
- Modular design for future expansion

## Hardware / Software Stack

### Hardware
- STM32 microcontroller
- Analog signal source
- W5500 Ethernet controller

### Software
- STM32 HAL / CMSIS
- FreeRTOS
- C language
- TCP/IP communication over W5500

## Project Structure
```text
firmware/
├── signal-processing/     # STM32 firmware for signal acquisition and processing
├── signal-generator/      # STM32F103-based signal generator
host-application/          # C# application for frame parsing and visualization
docs/                      # Test images and supporting documentation
```

## Future Work
- Real-signal frequency analysis using CMSIS-DSP RFFT for ADC data processing
- Complex-signal frequency analysis using CMSIS-DSP CFFT for IQ baseband processing




