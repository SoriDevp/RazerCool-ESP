# Bitácora — RazerCool-ESP

## 2026-12-22 — Bootstrap, hardware validado y esqueleto MVP (Fases 0, 1 y 2)

- Bootstrap completado en `AGENTS.md`; poda de reglas y skills no aplicables (`java-standards.md`, `java-spring-master/`, `redaccion-natural/`).
- Hardware verificado en banco para 3× Power Logic `PLD10015B12H` (conector único de 4 pines): `1: GND`, `2: +12 V`, `3: TACH` (`0 V`, pull-up `10 kΩ` a `3.3 V`), `4: PWM` (`~6 V` en reposo).
- Etapa driver elegida: `PN2222A` (NPN TO-92, `E-B-C`) con `1 kΩ` en base (`GPIO25`), `10 kΩ` pull-down base→`GND`, colector→`Pin 4 (PWM)`, `PWM_INVERTED = true`.
- Creada estructura raíz: `.gitignore`, `docs/api-contract.md` y `desktop-dotnet/README.md` (reservado).
- Creado firmware ESP32 WROOM en `firmware/` (PlatformIO + Arduino C++: PWM 25 kHz, ISR `TACH`, NVS `Preferences`, Wi-Fi STA + mDNS + AP respaldo, REST `/api/v1/*` + WebSocket `/ws`, watchdog failsafe).
- Creado cliente Windows Tauri v2 en `desktop-tauri/`:
  - Backend Rust: `models.rs`, `curve_engine.rs` (con tests), `sensors.rs` (`GpuSensorProvider`, `NvmlProvider`, stub `AmdProvider`), `esp_client.rs`, `commands.rs`, `tray.rs`, `lib.rs` (autostart `--minimized` y `single-instance`).
  - Frontend React 19 + TS organizado por `features/` (`connection`, `telemetry`, `fan-control`, `curves`, `settings`) y `shared/`, con editor SVG interactivo de curva, validación Zod y tests Vitest.
  - Bundler NSIS configurado con `webviewInstallMode: embedBootstrapper`.
- Pendiente de ejecución local (fuera de sandbox): instalar dependencias (`npm install`), verificar/instalar `rustc`/`cargo` y PlatformIO (`pio`), compilar firmware y app Tauri, y ejecutar pruebas de banco.

## 2026-12-23 — Consolidación en cliente C# / .NET 8 (WPF) e instalador Windows

- Eliminado `desktop-tauri/`; el repositorio queda con `firmware/`, `desktop-dotnet/` y `assets/`.
- Actualizados `AGENTS.md`, `.gitignore` y `docs/api-contract.md` (rutas `bin/`/`obj/` de `desktop-dotnet/RazerCool.Desktop/`).
- Cliente `desktop-dotnet/RazerCool.Desktop/` completado y compilado (`net8.0-windows`, `LibreHardwareMonitorLib` nativa para CPU+GPU sin procesos externos, escala lógica `0 % → 0 %`, `1 % → 40 %`, `100 % → 100 %`, auto-detección USB Serie, sincronización automática NVS, envío automático del slider, histórico configurable `15 min`–`4 h`, gráficas RivaTuner incluso offline, botón Desconectar/Reconectar, controles oscuros en Ajustes por secciones, sección Acerca de con NyeStudio y toast flotante estilo SweetAlert de 5 s).
- Firmware `firmware/` actualizado con `cpuTempC` (`max(GPU, CPU)`), comandos `wifi_scan` / `wifi_save` / `wifi_status` en NVS (`wifi_v1`) sin AP de respaldo ni `secrets.h`. Comunicación activa restringida a USB Serie y tarjeta Wi-Fi oculta en UI por ahora.
- Instalador autocontenido generado con Inno Setup: `dist/installer/RazerCool-ESP-Setup-0.1.0.exe` (`48.2 MB`, `shellexec`, tarea programada elevada `/RL HIGHEST` al iniciar sesión, recursos embebidos con `pack://application:,,,/...`).
- Logos organizados en `assets/` (`nye-logo-v2.png`, `razercool-esp.ico`, `razercool-esp.png`); copias embebidas en `desktop-dotnet/RazerCool.Desktop/` siguen funcionando sin cambios de ruta.
