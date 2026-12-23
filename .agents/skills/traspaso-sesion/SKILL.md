---
name: traspaso-sesion
description: Prepara un traspaso mínimo de la sesión actual hacia otra conversación o modelo. Crea o sobrescribe HANDOFF.md con objetivo, estado, decisiones vigentes, cambios relevantes y siguiente paso. Úsalo cuando el usuario pida “resume la conversación”, “traspasa la sesión”, “prepara el handoff”, “cambio de modelo”, “cambio de conversación” o “pasa el testigo”.
---

# Traspaso de sesión

Crea o sobrescribe `HANDOFF.md` con un resumen mínimo y accionable de la sesión actual. Mantenlo por debajo de 50 líneas.

No revises el repositorio completo ni ejecutes comandos de estado salvo que falte un dato crítico para continuar. Usa preferentemente la información ya presente en la conversación.

## Contenido obligatorio

Escribe estas secciones, sin añadir otras:

# Handoff — <fecha>
## Objetivo activo
Una frase con el resultado que se busca obtener.

## Estado
Qué está hecho, qué está en curso y qué está bloqueado. Máximo 5 líneas.

## Decisiones vigentes
Solo decisiones que condicionen el siguiente paso. Máximo 5 elementos.

## Cambios relevantes
Archivos creados, modificados o eliminados que la siguiente sesión deba conocer. Máximo 10 elementos.

## Siguiente paso
La primera acción concreta que debe realizar la nueva sesión.

## Riesgos o supuestos
Solo supuestos que puedan provocar un error si se ignoran. Máximo 3 elementos.

## Reglas

- No incluyas alternativas descartadas, enlaces ni contexto histórico salvo que sean imprescindibles.
- No copies fragmentos largos de código, logs o documentación.
- No reescribas archivos del repositorio.
- Si necesitas ejecutar `git status` o leer un archivo para resolver una ambigüedad crítica, hazlo solo una vez y limita la salida a lo imprescindible.
- Sobrescribe `HANDOFF.md`; no añadas historial.
- No actualices `BITACORA.md` salvo que el usuario lo pida expresamente.

## Confirmación

Responde con una confirmación breve y entrega un prompt de arranque copiable:

“Continúa desde `HANDOFF.md`. No repitas trabajo ya completado. Empieza por: <siguiente paso>.”