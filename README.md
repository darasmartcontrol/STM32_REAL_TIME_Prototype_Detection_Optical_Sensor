# STM32_REAL_TIME_Prototype_Detection_Optical_Sensor

Prototype Detection Optical Sensor (Textile Machine)

This project implements a high-speed optical yarn/prototype detection sensor for textile machinery using an STM32G431 microcontroller. The sensor monitors two infrared channels separated by approximately 35 mm and detects the passage of a moving object ("maco") traveling at speeds exceeding 50 m/s.

Unlike conventional optical sensors that perform statistical processing over milliseconds, this design performs all detection within the microsecond range, allowing reliable operation on very high-speed weaving machines.

Main Features

•	Dual-channel infrared optical sensing 

•	STM32G431 running at 170 MHz 

•	Dual ADC acquisition using DMA 

•	16× ADC hardware oversampling 

•	Timer-triggered ADC sampling every 15 µs 

•	Detection latency of approximately 100–200 µs 

•	Automatic recalibration after each production cycle 

•	Infrared remote configuration 

•	WS2812 status LEDs driven by Timer + DMA 

•	Flash memory parameter storage with wear-leveling 

•	Deterministic state machine for fault detection 

________________________________________
High-Speed Detection Algorithm

The object passes two optical sensors only about 700 µs apart (35 mm at roughly 50 m/s). Therefore, traditional moving-average or Welford-based algorithms are unsuitable because they require many samples collected over milliseconds.

Instead, this project uses:

•	Timer-triggered ADC conversions every 15 µs 
•	Hardware oversampling (16×) 
•	Continuous comparison against dynamically calibrated reference values 
•	Very lightweight computations inside the ADC interrupt 

The complete detection decision is produced in roughly 100–200 µs, allowing reliable operation on fast textile machinery.
________________________________________
Automatic Adaptive Calibration

Rather than using a fixed threshold, the sensor continuously adapts to changes in:

•	ambient light 
•	emitter aging 
•	receiver sensitivity 
•	dust accumulation 
•	temperature drift 

Whenever the machine completes a normal production cycle and the object leaves the sensing area, the firmware automatically updates the reference ADC values. This allows the sensor to maintain stable performance without requiring manual recalibration.
________________________________________
Detection State Machine

One of the main challenges of this project is ensuring that the outputs are activated only when the moving object follows the expected sequence through both sensors.

A dedicated state machine validates every transition:

Idle

   │
   
   ▼
   
Sensor 1 triggered

   │
   
   ▼
   
Sensor 2 triggered

   │
   
   ▼
   
Object passed correctly

   │
   
   ▼
   
Automatic recalibration

Any unexpected transition—such as missing a sensor, incorrect timing, or excessive delay—is classified as a fault and handled separately. This approach significantly reduces false detections and makes the system robust against noise and abnormal machine behavior.
________________________________________
User Interface

The sensor can be configured without a computer using an infrared remote control.

Available functions include:

•	Detection sensitivity adjustment 
•	Detection timing selection 
•	Automatic calibration 
•	Output enable/disable 
•	Parameter storage in internal Flash memory 
Configuration values are stored using a lightweight wear-leveling technique, increasing Flash lifetime by avoiding repeated writes to the same memory location.
________________________________________
Visual Status Indication

A WS2812 RGB LED indicates the current operating state.

Examples include:

•	Normal operation 
•	Object detected 
•	Calibration in progress 
•	Calibration completed 
•	Fault detected 
•	Parameter adjustment modes 
The LEDs are driven using Timer + DMA, allowing smooth animations with virtually no CPU overhead.
________________________________________
STM32 Peripherals Used

•	ADC + DMA 
•	Hardware ADC Oversampling 
•	Timer-triggered ADC conversions 
•	TIM1 
•	TIM2 
•	TIM4 Input Capture (IR remote) 
•	TIM8 PWM + DMA (WS2812 LEDs) 
•	TIM16 profiling and timing measurements 
•	Flash memory programming 
•	LPUART (debugging) 
•	GPIO register-level programming 
________________________________________
Software Techniques

•	Microsecond real-time processing 
•	Interrupt-driven architecture 
•	DMA-based peripheral transfers 
•	Deterministic finite-state machine 
•	Adaptive threshold calibration 
•	Flash wear-leveling 
•	Register-level GPIO optimization 
•	Non-blocking LED animations 
•	Remote configuration via NEC infrared protocol

