# DJFX Patch for OWL Pedal

A DJ-style filter effect patch for the [OWL Pedal](https://www.rebeltech.org/product/owl-pedal/) built with the [OpenWare](https://github.com/RebelTechnology/OpenWare) SDK.

## What It Does

DJFX brings classic DJ mixer-style filtering to your pedalboard. Sweep through frequencies with musical, resonant filters that respond naturally across the full range of the knob.

**Features:**
- **High-Pass Filter** (Knob A) - Sweepable resonant HPF with auto-bypass at minimum, saturation at high resonance, and musically-tuned frequency/resonance curves
- **Low-Pass Filter** (Knob B) - Smooth 1-pole LPF with frequency compensation and auto-bypass at maximum
- **Limiter** (Knob D) - Lookahead brick-wall limiter to tame peaks from resonant sweeps (0 to -12dB threshold)

## Controls

| Parameter | Control | Description |
|-----------|---------|-------------|
| PARAMETER_A | HighPass | HPF cutoff - turn up to remove low frequencies |
| PARAMETER_B | LowPass | LPF cutoff - turn up to remove high frequencies |
| PARAMETER_D | Limiter | Limiter threshold depth |

## Building

This patch uses the RebelTech OpenWare Lab SDK. The build scripts handle copying source files and compilation.

### Build for Hardware (SysEx)

```bash
cd DJFX
./build-sysex.sh
```

Outputs `patch.syx` for uploading to OWL hardware.

### Build for Web

```bash
cd DJFX
./build-web.sh
```

Builds a web-compatible version for browser testing.

## Project Structure

```
DJFX/
├── DJFXPatch.cpp/hpp  # Main patch entry point
├── ui.cpp/hpp         # Parameter mapping and musical curves
├── filter.hpp         # Base filter template
├── biquad.cpp/hpp/tpp # Biquad filter implementations (HP, LP, 1-pole)
├── filter_decorator.* # Filter decorators (bypass, saturation, compensation)
├── fast_limiter.*     # Lookahead limiter
├── limiter_base.*     # Limiter base class
└── build-*.sh         # Build scripts
```

## License

See the main OpenWare repository for license details.
