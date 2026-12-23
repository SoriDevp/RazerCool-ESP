---
name: iniciar-proyecto
description: Realiza el onboarding mínimo de un proyecto derivado de Dev Codex. Entrevista al usuario, completa el bloque de contexto de AGENTS.md y propone una lista exacta de reglas y skills que pueden eliminarse. No borres archivos ni inicies implementación sin confirmación explícita. Úsalo cuando el usuario diga “iniciar proyecto”, “nuevo proyecto”, “configurar proyecto”, “setup inicial” o cuando AGENTS.md tenga “Estado de bootstrap: PENDIENTE”.
---

# Inicio de proyecto

No crees carpetas, no sugieras comandos de instalación ni generes código hasta terminar este procedimiento. Si el usuario mantiene el propio Dev Codex, no lo ejecutes.

## 1. Entrevista mínima

Haz como máximo tres preguntas por turno. No repitas preguntas cuya respuesta ya consta en `AGENTS.md`, `README.md` o la conversación.

1. ¿Qué problema concreto resuelve el proyecto y quién lo usará?
2. ¿Qué tipo es: Fullstack, Backend API, Frontend SPA, CLI/librería o documental?
3. ¿Qué stack usará y qué queda expresamente fuera del MVP?

Si el proyecto es documental, pregunta además si requiere memoria, TFG/TFC o informes y si debe configurar `VOICE.md`.

## 2. Actualizar AGENTS.md

Sustituye únicamente los marcadores `{{...}}` del bloque “Contexto del proyecto”. Cambia “Estado de bootstrap” a `COMPLETADO` y ajusta el bloque “Entorno” solo si no es Windows/PowerShell.

No modifiques otras secciones de `AGENTS.md` sin confirmación explícita.

## 3. Proponer poda

Compara el stack acordado únicamente con esta lista fija. No busques otros archivos ni leas carpetas de skills para “confirmar”.

| Si no se usa | Proponer eliminar |
|---|---|
| Java / Spring | `.agents/rules/java-standards.md`, `.agents/skills/java-spring-master/` |
| React | `.agents/rules/react-standards.md`, `.agents/skills/react-guide/` |
| TypeScript, cuando React tampoco se usa | `.agents/rules/typescript-standards.md`, `.agents/skills/typescript-expert/` |
| Redacción de memorias o informes | `.agents/rules/writing-standards.md`, `.agents/skills/redaccion-natural/` |

No elimines nada en este paso. Muestra la lista exacta y espera una confirmación explícita como “elimínalos”, “poda el codex” o “confirma la poda”.

## 4. Detenerse

No reinicies `README.md`, `HANDOFF.md` ni `BITACORA.md`; no elijas el hito cero ni invoques `unidad-trabajo` hasta que el usuario confirme la poda y solicite explícitamente continuar.