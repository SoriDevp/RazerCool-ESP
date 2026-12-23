---
trigger: model_decision
description: "Aplica al redactar bitácoras de desarrollo, notas de implementación, decisiones técnicas, changelogs internos, instrucciones para el agente o documentación técnica de trabajo. Usa estilo telegráfico, directo y sin adornos. No aplica a documentación final para lectura humana."
---

# Documentación de desarrollo

## Estilo

- Escribe en estilo telegráfico: frases cortas, directas y sin adornos.
- Usa presente o pasado simple; evita futuro innecesario.
- Usa voz activa.
- Elimina adjetivos vacíos: “robusto”, “eficiente”, “moderno”, “óptimo”.
- Elimina conectores de relleno: “además”, “por otro lado”, “en este sentido”.
- No expliques lo obvio.
- No repitas información que ya está en el código, el commit o la issue.

## Estructura

Para cada entrada de bitácora usa este orden:

```text
## <fecha> — <unidad de trabajo>

### Objetivo
<una frase>

### Cambios
- <archivo o módulo>: <qué cambió>
- <archivo o módulo>: <qué cambió>

### Decisiones
- <decisión>: <motivo breve>

### Pendiente
- <tarea pendiente>
```

## Reglas de contenido

- Registra solo lo que cambia el estado del proyecto.
- Registra decisiones y su motivo, no opiniones.
- Registra comandos ejecutados solo si son relevantes.
- Registra errores solo si afectan a la solución.
- No escribas resúmenes de lo que ya está en el código.
- No expliques el código línea a línea.
- No uses listas para decorar; úsalas solo para enumerar cambios, decisiones o pendientes.

## Prohibido

- Prosa larga.
- Introducciones y conclusiones genéricas.
- Adjetivos vacíos.
- Conectores de relleno.
- Repetición de información.
- Explicación de código obvio.
- Resúmenes de secciones.