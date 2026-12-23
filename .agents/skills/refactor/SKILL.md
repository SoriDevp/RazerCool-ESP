---
name: refactor
description: Registra y ejecuta refactorizaciones acotadas. Úsalo cuando el usuario pida refactorizar, reorganizar, simplificar o mejorar código sin cambiar el comportamiento observable.
---

# Refactorización

## Registro

Añade o actualiza una entrada en `docs/refactors/REFACTORS.md`.

- Si no existe una sección con la fecha actual, créala al final:

```markdown
## YYYY-MM-DD
```

- Añade una entrada breve debajo de esa fecha:

```markdown
- **<título breve>:** <qué se refactorizó>; <motivo, si aporta valor>. Verificación: <comando o comprobación>.
```

## Reglas

- Máximo dos líneas por entrada.
- Una sola sección de fecha por día.
- No repitas la fecha para cada refactor.
- No crees un archivo por refactor.
- No incluyas objetivo, decisiones técnicas ni explicaciones extensas.
- Si el refactor cambia comportamiento observable, contratos o arquitectura, propone una unidad de trabajo.