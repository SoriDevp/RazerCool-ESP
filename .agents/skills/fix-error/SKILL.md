---
name: fix-error
description: Registra y resuelve correcciones de errores. Úsalo cuando el usuario pida corregir un bug, fallo, error o comportamiento incorrecto.
---

# Corrección de error

## Registro

Añade o actualiza una entrada en `docs/fixes/FIXES.md`.

- Si no existe una sección con la fecha actual, créala al final:

```markdown
## YYYY-MM-DD
```

- Añade una entrada breve debajo de esa fecha:

```markdown
- **<título breve>:** <qué se corrigió>; <causa o motivo, si aporta valor>. Verificación: <comando o comprobación>.
```

## Reglas

- Máximo dos líneas por entrada.
- Una sola sección de fecha por día.
- No repitas la fecha para cada corrección.
- No crees un archivo por corrección.
- No incluyas objetivo, decisiones técnicas ni explicaciones extensas.
- Si el fix implica migración, cambio de contrato o decisión arquitectónica, propone una unidad de trabajo.