# gibb-abu-flagship

Firmware, tools and documentation for **Flagship**, the radio-controlled model airplane
built in the Vertiefungsarbeit *"Vom Papierflieger zum Flaggschiff – Die Entwicklung
eines selbstgebauten Modellflugzeugs"* (gibb Bern, ABU, 2026) by Miloh Zwahlen and
Ben Röthlisberger.

The flagship is the third iteration after a paper plane and the rubber-powered
"Caveman". It flies with a **self-built radio control** (two Arduino Nano ESP32 talking
via ESP-NOW), measures its attitude, altitude and speed, can **stabilise itself
automatically** and streams all data to a laptop for evaluation.

## Repository layout

| Path | Content |
|---|---|
| [`CLAUDE.md`](CLAUDE.md) | Project context and working rules (for Claude Code and humans) |
| [`docs/`](docs/README.md) | Hardware, wiring, setup, bench tests, decisions, progress |
| [`firmware/`](firmware/) | PlatformIO project: flight firmware, ground station firmware, unit tests |
| [`tools/`](tools/) | PC tools (telemetry logger, plots) – planned |

## Quick start

1. Set up the development environment: [`docs/dev-setup.md`](docs/dev-setup.md)
2. Wire the boards: [`docs/wiring.md`](docs/wiring.md)
3. Build, upload and run the bench tests: [`docs/bench-tests.md`](docs/bench-tests.md)

```bash
cd firmware
pio test -e native            # unit tests on the PC
pio run -e flight -t upload   # flight firmware -> Nano in the airplane
pio run -e ground -t upload   # ground firmware -> Nano in the ground station
pio device monitor            # serial monitor, 115200 baud
```

## Status

See [`docs/progress.md`](docs/progress.md).

## Use of AI

Large parts of the code and documentation were created with the help of Claude
(Anthropic). Details: [`docs/ai-usage.md`](docs/ai-usage.md).
