---
trigger: model_decision
description: "Aplica antes de proponer, añadir o instalar una dependencia externa: necesidad real, alternativa nativa, mantenimiento y riesgos."
---

# Dependencias (YAGNI)

No añadas una dependencia externa de forma anticipada. Cada paquete debe responder a una necesidad real, inmediata y no cubierta por el lenguaje, runtime o dependencias ya presentes.

Antes de proponer una librería, comprueba si el lenguaje o runtime la resuelve de forma nativa. Si existe una alternativa nativa razonable, úsala.

Al proponer una dependencia, indica brevemente:

1. Necesidad concreta que resuelve.
2. Alternativa nativa descartada y motivo.
3. Riesgos conocidos: mantenimiento, licencia, tamaño, seguridad o compatibilidad.
4. Cómo se verificará su integración.

No instales ni modifiques dependencias sin confirmación explícita del usuario.

No realices búsquedas web para evaluar CVEs, releases o mantenimiento salvo que el usuario lo solicite expresamente o que la dependencia sea crítica para producción.