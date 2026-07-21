# v2.5 release status

## Completed in source

- Clock UI redesign.
- One-minute unit-digit partial update.
- Ten-minute full clean.
- Landscape standby onboarding.
- Vietnamese/English renderer and Web controls.
- Vietnamese lunar-date conversion.
- Low-duty LED pulses.
- Protocol v5 and Quick start.
- Updated tests and documentation.

## Verified in the development environment

- Host C tests: passed.
- EPD command-sequence tests: passed.
- Renderer full/partial tests: passed.
- PackBits/direct-stream tests: passed.
- Web JavaScript syntax: passed.
- Protocol constants synchronized between C and JavaScript: passed.
- Non-Nordic C modules compiled with the project warning flags: passed.

## Requires physical-board verification before tagging Stable

- ARM build with the user's local nRF5 SDK 12.3.0 installation.
- Flash/RAM size after linking libm for lunar conversion.
- Visual alignment on the real 400×300 panel.
- Partial waveform/ghosting over multiple hours.
- LED perceived brightness on the actual PCB.
- RTC drift and BLE reconnect behavior.
- OTA bootloader; capability remains disabled until this is complete.
