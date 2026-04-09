
# Signal Processing (Time Domain)-STM32

This project implements **real-time time-domain signal processing** using **STM32 ADC with DMA and FreeRTOS**

## Sampling Overview
- **Sampling Method:**
ADC sampling is triggered by a hardware timer to ensure deterministic and jitter-free sampling.

- **Sampling Frequency:**
The sampling frequency is derived from the timer trigger and system clock configuration, allowing stable sampling up to **~10 KHz input signal bandwidth**,in compliance with the **Nyquist criterion**.

## Measured Signal Parameters
The system calculates the following parameters in real time :
- Signal frequency
- Maximum voltage (Vmax)
- Minimum voltage (Vmin)
- Peak-to-peak voltage (Vpp)
- Duty cycle
- Rise time
- Fall time

## Data Processing
Raw ADC samples are acquired via **DMA**, processed in the time domain, and converted to physical voltage using ADC resolution and reference voltage.

## Communication Interfaces
- **TCP/IP:** Streaming raw ADC sampling to PC for real-time plotting and visualization
- **UART:** Sending calculated signal parameters for monitoring and logging

## System Architecture 
The project is built on **FreeRTOS**, separating acquisition, processing, and communication tasks to achieve reliable real-time performance.

## Key Features
- Deterministic ADC sampling using timer trigger
- DMA-based data acquisition (low CPU overhead)
- Real-time signal parameter extraction (TCP & UART)
- Scalable design for future FFT / frequency-domain processing


