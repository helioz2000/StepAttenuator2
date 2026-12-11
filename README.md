# StepAttenuator 2
### Step Attenuator for Marconi 2955

To replace the original electro-mechanical Step Attenuator which suffers from wear of electro-mechnical components.

The board is mechanically compatible with the original Marconi step attenuator 

The MCU is normally in deep sleep mode (no clock) to prevent interference. It only wakes up when the MI2955 issues a command to change the attenuation setting.

100dB Attenuation is achieve with 5 x 20dB pads and a bypass relay for each pad.
Each pas/relay combination is housed a shielded box made from Nicel Silver. The images below show the clips which hold the shield box in place over the components.

[Performance Data](Doc/Performance/README.md)

[Circuit PDF](Doc/SA2_Circuit.pdf)

![Step Attenuator 3D Model](Doc/SA2_3D.png)
---
Detail showing the clips which hold the shield box:
![Step Attenuator Shield Clips](Doc/SA2_3D_Shield.png)
---
Assmebled PCB:
![PCB Photo](Doc/SA2_PCB1.jpg)
---
MCU & Relay Driver:
![Step Attenuator Circuit MCU](Doc/SA2_Circuit_MCU.png)
---
Attenuator & Bypass relays
![Step Attenuator Circuit](Doc/SA2_Circuit_Atten.png)
---
