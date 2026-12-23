# Contrato de API — RazerCool-ESP (v1)

Contrato compartido entre `firmware/` (ESP32 WROOM) y `desktop-dotnet/` (cliente Windows C# / .NET).

**Versión base:** `/api/v1`  
**Puerto HTTP/WebSocket por defecto:** `80`  
**Hostname mDNS:** `razercool.local`  
**Canal PWM:** único (`1` salida compartida para los 3 ventiladores `PLD10015B12H` en paralelo, `PWM_INVERTED = true` por driver `PN2222A`).

## Autenticación (opcional en LAN)

Cuando `API_TOKEN` está definido y no es vacío en `firmware/include/secrets.h`:
- Endpoints HTTP: cabecera `X-Api-Key: <token>`.
- WebSocket `/ws`: parámetro query `?token=<token>`.

Si falta o no coincide, el ESP32 responde `401 Unauthorized` con `ProblemDetail`.

## DTOs

### `StatusDto`
```json
{
  "device": "RazerCool-ESP",
  "fwVersion": "0.1.0",
  "uptimeSec": 124,
  "rssiDbm": -58,
  "wifiMode": "sta",
  "ip": "192.168.1.42",
  "mode": "auto",
  "failsafeActive": false,
  "gpuTempC": 62.5,
  "cpuTempC": 58.0,
  "targetDutyPct": 60,
  "appliedDutyPct": 60,
  "rpm": 1950,
  "lastTelemetryAgeMs": 820
}
```
- `wifiMode`: `"sta" | "ap"`
- `mode`: `"auto" | "manual"`
- `gpuTempC`: `number | null` (nulo si aún no ha llegado telemetría)
- `cpuTempC`: `number | null` (nulo si no hay sensor CPU disponible). En modo automático, el ESP32 usa `max(gpuTempC, cpuTempC)` sobre las temperaturas disponibles.

### `CurvePointDto`
```json
{
  "tempC": 50,
  "dutyPct": 40
}
```

### `ConfigDto`
```json
{
  "schemaVersion": 1,
  "mode": "auto",
  "minDutyPct": 40,
  "hysteresisC": 2.0,
  "failsafeDutyPct": 60,
  "failsafeTimeoutSec": 10,
  "manualDutyPct": 50,
  "curve": [
    { "tempC": 35, "dutyPct": 0 },
    { "tempC": 50, "dutyPct": 25 },
    { "tempC": 65, "dutyPct": 55 },
    { "tempC": 78, "dutyPct": 85 },
    { "tempC": 85, "dutyPct": 100 }
  ]
}
```

### `ProblemDetail` (`application/problem+json`)
```json
{
  "type": "about:blank",
  "title": "Validation failed",
  "status": 400,
  "detail": "dutyPct must be an integer between 0 and 100"
}
```

## Endpoints HTTP

| Método | Ruta | Propósito | Cuerpo entrada | Respuesta `200 OK` | Errores |
|---|---|---|---|---|---|
| `GET` | `/api/v1/status` | Salud, Wi-Fi, modo, temperatura, duty y RPM | — | `StatusDto` | `401` |
| `GET` | `/api/v1/config` | Leer configuración persistida en NVS | — | `ConfigDto` | `401` |
| `PUT` | `/api/v1/config` | Validar y persistir configuración/curva en NVS | `ConfigDto` | `ConfigDto` | `400`, `401`, `500` |
| `POST` | `/api/v1/fan/duty` | Activar modo manual y fijar duty inmediato (reinicia watchdog) | `{ "dutyPct": 65 }` | `StatusDto` | `400`, `401` |
| `POST` | `/api/v1/telemetry/temp` | Enviar temperaturas GPU/CPU y actualizar watchdog (`max` gobierna la curva) | `{ "gpuTempC": 62.5, "cpuTempC": 58.0 }` | `StatusDto` | `400`, `401` |

## WebSocket `/ws`

### Servidor → Cliente (cada 1 s y al cambiar estado)
```json
{ "type": "status", "data": { ...StatusDto } }
```

### Cliente → Servidor
- Fijar duty manual:
  `{ "type": "set_duty", "dutyPct": 65 }`
- Enviar temperaturas GPU/CPU:
  `{ "type": "set_temp", "gpuTempC": 62.5, "cpuTempC": 58.0 }`
- Cambiar modo:
  `{ "type": "set_mode", "mode": "auto" }` (o `"manual"`)
- Ping:
  `{ "type": "ping" }` → respuesta `{ "type": "pong" }`

## Transporte Serie (USB UART, `115200` baudios, NDJSON)

Alternativa seleccionable por configuración cuando el cliente Windows se conecta por USB al ESP32 sin usar Wi-Fi.

- **Formato:** una línea JSON por mensaje terminada en `\n`.
- **Logs de arranque:** las líneas que no empiezan con `{` (por ejemplo `[WiFi] ...`) deben ignorarse por el cliente.
- **Comandos Cliente → ESP32 y respuesta:**
  - `{ "type": "ping" }` → `{ "type": "pong" }`
  - `{ "type": "get_status" }` → `{ "type": "status", "data": { ...StatusDto } }`
  - `{ "type": "get_config" }` → `{ "type": "config", "data": { ...ConfigDto } }`
  - `{ "type": "save_config", "data": { ...ConfigDto } }` → `{ "type": "config", "data": { ...ConfigDto } }`
  - `{ "type": "set_duty", "dutyPct": 65 }` → `{ "type": "status", "data": { ...StatusDto } }`
  - `{ "type": "set_temp", "gpuTempC": 62.5, "cpuTempC": 58.0 }` → `{ "type": "status", "data": { ...StatusDto } }`
  - `{ "type": "set_mode", "mode": "auto" | "manual" }` → `{ "type": "status", "data": { ...StatusDto } }`
  - Error de validación o almacenamiento → `{ "type": "error", "detail": "..." }`

## Validaciones

- `dutyPct` / `manualDutyPct`: entero en `[0, 100]`.
- `minDutyPct`: entero en `[0, 80]` (por defecto `40` para los `PLD10015B12H`). Mapeo lineal a PWM real: `0 %` → `0 %` (apagado), `1 %` → `minDutyPct`, `100 %` → `100 %` (`minDutyPct + round((d - 1) * (100 - minDutyPct) / 99)`).
- `hysteresisC`: número finito en `[0, 10]`.
- `gpuTempC`: número finito en `[0, 120]`.
- `failsafeDutyPct`: entero en `[30, 100]`.
- `failsafeTimeoutSec`: entero en `[5, 60]`.
- `curve`: entre `2` y `10` puntos; `tempC` estrictamente creciente en `[0, 110]`; `dutyPct` entero en `[0, 100]`.

## Cambios incompatibles

Versión inicial (`v1`). Sin cambios previos.
