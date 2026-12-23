<p align="center">
  <img src="assets/razercool-esp.png" alt="RazerCool-ESP" width="120" />
</p>

<h1 align="center">RazerCool-ESP</h1>

<p align="center">
  Control térmico PWM para ventiladores de gráfica de 4 hilos (12 V) gobernado por un ESP32 WROOM y una aplicación Windows (C# / .NET 8 WPF) que lee temperaturas de GPU y CPU en tiempo real.
</p>

---

## Descripción del proyecto

RazerCool-ESP nace para aprovechar ventiladores de disipación de una gráfica (3× `PLD10015B12H`, 12 V) como sistema de refrigeración activa para un portátil. Como la señal `PWM` interna de estos ventiladores trabaja por encima de los `3.3 V` que tolera un ESP32 (~`5–6 V` en reposo), el circuito intercala una etapa NPN open-collector con un **`PN2222A`** que aísla al microcontrolador, mantiene `12 V` fijos para una lectura limpia de tacómetro y ofrece seguridad natural (*failsafe*: si el ESP32 se apaga o reinicia, el transistor queda cortado y los ventiladores suben al 100 %).

La aplicación de escritorio en Windows lee las temperaturas nativas de **GPU y CPU** con `LibreHardwareMonitorLib` (sin programas auxiliares), se conecta automáticamente por **USB Serie** y envía los datos al ESP32, que regula la curva usando **`max(GPU, CPU)`** y guarda toda la configuración en su memoria **NVS**.

**Fuera del alcance actual:** RGB y actualización OTA. La comunicación Wi-Fi queda preparada en firmware pero desactivada en la interfaz por ahora.

## Componentes necesarios (BOM)

| Cantidad | Componente | Detalle / función |
|---|---|---|
| 1 | **ESP32 WROOM** (DevKit v1 / `esp32dev`) | Controlador PWM (`25 kHz`), lectura de RPM y comunicación USB Serie |
| 3 | **Ventiladores 4 hilos 12 V** (`Power Logic PLD10015B12H`) | `0.55 A` c/u (`1.65 A` / `~19.8 W` en paralelo) |
| 1 | **Transistor NPN `PN2222A`** (encapsulado TO-92) | Etapa open-collector inversora para manejar el pin `PWM` (`5–6 V`) |
| 1 | **Resistencia `1 kΩ`** (1/4 W) | Resistencia de base (`R1`: `GPIO25` → `Base`) |
| 2 | **Resistencias `10 kΩ`** (1/4 W) | `R2`: pull-down `Base → GND` (failsafe en arranque) · `R3`: pull-up `TACH → 3.3 V` |
| 1 | **Fuente de alimentación `12 V DC`** | Recomendado **≥ 2.5–3 A** con margen sobre los `1.65 A` nominales |
| 1 | **Interruptor de corte** | Corta los `12 V` de la fuente cuando se apaga el portátil |
| 1 | **Cable USB de datos** | Alimentación y comunicación serie (`115200` baudios) con el PC |
| — | Protoboard o placa perforada + cables | Montaje del `PN2222A` y las tres resistencias |

## Esquema de conexión

<p align="center">
  <img src="assets/esquema.jpeg" alt="Esquema de conexión RazerCool-ESP" width="760" />
</p>

### Pinout verificado (`PLD10015B12H` — enganches del conector hacia ti, `1` a `4`)

| Pin | Señal | Medición en banco | Conexión |
|---|---|---|---|
| `1` | `GND` | Masa común | Al `GND` común (fuente `12 V` + `GND` ESP32 + Emisor `PN2222A`) |
| `2` | `+12 V` | Alimentación fija | Al positivo `+12 V` tras el interruptor (nunca al ESP32) |
| `3` | `TACH` | `0 V` en reposo (open-collector) | A `GPIO26` del ESP32 con `R3 (10 kΩ)` pull-up a **`3.3 V`** |
| `4` | `PWM` | **`~6 V`** en reposo (pull-up interno) | Al **Colector (`C`)** del `PN2222A` (nunca directo al ESP32) |

### Patillaje `PN2222A` (TO-92, cara plana al frente y patas hacia abajo)

- **Izquierda (`E` — Emisor):** a `GND` común.
- **Centro (`B` — Base):** a `R1 (1 kΩ)` (hacia `GPIO25`) y a `R2 (10 kΩ)` (hacia `GND`).
- **Derecha (`C` — Colector):** al `Pin 4 (PWM)` de los ventiladores.

> **Advertencia eléctrica:** nunca conectes `12 V` ni el pin `PWM` (`~6 V`) directamente a un GPIO del ESP32. El pull-up de `TACH` debe ir siempre a **`3.3 V`** (nunca a `5 V` ni `12 V`).

## Pasos de construcción

1. **Verificar el conector de los ventiladores** (si cambias de modelo o todos los cables son negros):
   - Con el multímetro en **modo diodo** (sin alimentación), localiza el pin `GND` (punta roja en `GND` muestra `~0.6–0.7 V` hacia `TACH` y `PWM`).
   - Alimenta solo `+12 V` y `GND` con el ESP32 desconectado y mide en DC respecto a `GND`: el pin con tensión fija (`~3.3–6 V`) es `PWM`; el que queda cerca de `0 V` es `TACH`.
2. **Montar la etapa `PN2222A`:**
   - Coloca `E` a `GND` común, `B` a `R1 (1 kΩ)` → `GPIO25`, añade `R2 (10 kΩ)` entre `B` y `GND`, y conecta `C` al `Pin 4 (PWM)`.
3. **Conectar tacómetro y alimentación:**
   - Conecta `Pin 3 (TACH)` a `GPIO26` y añade `R3 (10 kΩ)` entre `GPIO26` y el pin **`3.3 V`** del ESP32.
   - Une el negativo de la fuente de `12 V`, el `Pin 1 (GND)` de los ventiladores y el `GND` del ESP32 en una **masa común**.
   - Intercala el interruptor físico en el positivo de `12 V` hacia el `Pin 2 (+12 V)` de los ventiladores.
4. **Cargar el firmware en el ESP32:**
   - Conecta el ESP32 por USB (con el interruptor de `12 V` apagado inicialmente) y sube el firmware con PlatformIO (`pio run -t upload`).
   - Como la etapa NPN invierte la señal, el firmware ya lleva configurado `PWM_INVERTED = true`.
5. **Instalar la aplicación Windows:**
   - Ejecuta `dist/installer/RazerCool-ESP-Setup-0.1.0.exe` (o compílalo según la sección siguiente).
   - La app se ejecuta como administrador (necesario para leer temperaturas de CPU), detecta automáticamente el puerto `COM` y sincroniza la configuración guardada en la NVS del ESP32.
6. **Primera prueba:**
   - Enciende el interruptor de `12 V`.
   - En **Inicio**, prueba el control manual (por ejemplo `1 %` → `40 %` real, `50 %` → `70 %`, `100 %` → `100 %`) y comprueba la lectura de `RPM`.
   - Ajusta tu curva en **Inicio**, pulsa **GUARDAR** y cambia a **AUTO (CURVA)**.

## Funcionalidades del software

- **Inicio:** diales en vivo (`GPU TEMP`, `CPU TEMP`, `FAN SPEED` con `RPM` y `% PWM` real), selector `AUTO / MANUAL`, slider de envío automático y editor interactivo de curva (`max(GPU, CPU)`).
- **Curvas:** cuatro gráficas estilo RivaTuner (`GPU`, `CPU`, `Velocidad`, `RPM`) con histórico configurable (`15 min` a `4 h`). Las temperaturas de GPU y CPU se muestran aunque el ESP32 esté desconectado.
- **Ajustes:** controles en modo oscuro separados por secciones (*Conexión*, *Control térmico y seguridad*, *Gráficas y sistema* y *Acerca de*), botón **Desconectar / Reconectar** en barra superior para liberar el puerto `COM` y notificaciones flotantes temporales al guardar.
- **Escala útil de velocidad:** `0 %` → `0 %` (apagado), `1 %` → velocidad mínima (`40 %` por defecto para los `PLD10015B12H`), `100 %` → `100 %`.

## Estructura del repositorio

```text
RazerCool-ESP/
├── assets/                          # Logos e icono de la aplicación
├── docs/
│   └── api-contract.md              # Contrato HTTP, WebSocket y Serie NDJSON
├── firmware/                        # Proyecto PlatformIO + Arduino (ESP32 WROOM)
└── desktop-dotnet/
    ├── RazerCool.Desktop/           # Cliente Windows C# / .NET 8 (WPF)
    └── installer/
        └── RazerCool-ESP.iss        # Script de instalador Inno Setup
```

## Compilación y empaquetado

### Firmware ESP32

```powershell
cd firmware
pio run
pio run -t upload
```

### Cliente Windows (.NET 8)

```powershell
cd desktop-dotnet\RazerCool.Desktop
dotnet build
Start-Process "bin\Debug\net8.0-windows\RazerCool-ESP.exe" -Verb RunAs
```

### Instalador Windows (Inno Setup 6)

```powershell
cd desktop-dotnet\RazerCool.Desktop
dotnet publish -c Release -r win-x64 --self-contained true -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -o "..\..\dist\win-x64"
& "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe" "..\installer\RazerCool-ESP.iss"
```

El instalador se genera en `dist/installer/RazerCool-ESP-Setup-0.1.0.exe`.

---

<p align="center">
  <a href="https://github.com/NyeStudio">
    <img src="assets/nye-logo-v2.png" alt="NyeStudio" height="36" />
  </a><br />
  Desarrollado por <a href="https://github.com/NyeStudio"><strong>NyeStudio</strong></a> · Tech Lead: Esteban Calo (Soridev)
</p>
