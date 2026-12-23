---
name: podar-codex
description: Elimina reglas, skills y archivos heredados de Dev Codex que no aplican al proyecto, usando una lista exacta previamente confirmada por el usuario. Úsalo solo cuando el usuario confirme expresamente la poda tras `iniciar-proyecto`.
---

# Podar Dev Codex

Elimina únicamente los elementos que el usuario haya confirmado explícitamente. No busques archivos adicionales ni amplíes la lista por tu cuenta.

Antes de eliminar, muestra la lista final y pide una confirmación explícita. Después:

1. Elimina las reglas y carpetas de skills confirmadas.
2. Elimina `CONTRIBUTING.md` solo si el usuario confirma que este repositorio es un proyecto derivado, no el propio Dev Codex.
3. Si el usuario confirma que el proyecto es nuevo, reemplaza `README.md` por un borrador breve y elimina `HANDOFF.md`.
4. Si el usuario confirma que desea reiniciar la bitácora, reemplaza `BITACORA.md` con la plantilla mínima.
5. No crees código, dependencias ni la primera unidad de trabajo sin una orden explícita.