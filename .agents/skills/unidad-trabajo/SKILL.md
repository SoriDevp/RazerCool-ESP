---
name: refactor
description: Registra y ejecuta refactorizaciones acotadas. Úsalo cuando el usuario pida refactorizar, reorganizar, simplificar o mejorar código sin cambiar el comportamiento observable.
---

# Refactor

## Alcance

- No cambies comportamiento observable.
- No añadas funcionalidad.
- No cambies contratos públicos salvo que el usuario lo pida expresamente.
- Limita el cambio al módulo, componente o capa indicada.

## Registro

Al terminar, añade una entrada breve en `BITACORA.md`:

```markdown
## YYYY-MM-DD — Refactor

- **Ámbito:** <módulo o componente>
- **Cambio:** <qué se reorganizó o simplificó>
- **Motivo:** <por qué>
- **Verificación:** <comando o comprobación>
- **Resultado:** <correcto / pendiente>
```

## Reglas

- No crees `unidad.md` salvo que el refactor implique una decisión arquitectónica.
- No documentes alternativas descartadas.
- No copies contexto del repositorio.
- Si el refactor supera el alcance acotado, propone crear una unidad de trabajo.