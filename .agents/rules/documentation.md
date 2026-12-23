---
trigger: model_decision
description: "Aplica al cerrar una unidad de trabajo, hito o jornada de trabajo. Registra una entrada breve en BITACORA.md sin repetir la documentación de ingeniería."
---

# Bitácora

Mantén un único `BITACORA.md` en la raíz. Registra solo hitos, unidades cerradas o jornadas de trabajo; no registres cada cambio menor.

## Entrada

Añade la nueva entrada al principio del archivo, con este formato:

```markdown
## YYYY-MM-DD — <unidad o hito>
- Hecho: <resultado principal>
- Decisión: <decisión técnica clave y motivo, si aplica>
- Pendiente: <siguiente acción>
```

Máximo cinco líneas por entrada. No incluyas código, logs, alternativas descartadas ni explicaciones largas.

## Rotación

Cuando el archivo supere 30 entradas o 200 líneas, mueve las entradas más antiguas a `docs/history/bitacora-<año>.md`. No elimines historial sin confirmación explícita.

## Cuándo no registrar

No añadas una entrada para cambios triviales, errores corregidos sin impacto o trabajo en curso. Registra solo cuando se cierra una unidad, un hito o una jornada.