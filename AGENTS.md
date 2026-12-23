feat: Add TypeScript engineering standards and guidelines

Rige a cualquier agente en este repositorio y en los proyectos derivados. Se carga en cada turno: mantenlo breve.

## Contexto del proyecto
* **Estado de bootstrap:** COMPLETADO
* **Nombre:** RazerCool-ESP
* **Propósito:** Software embebido en ESP32 WROOM para control PWM de ventiladores de GPU (4 hilos, 12 V) y cliente Windows de lectura de temperaturas y control (fuera del MVP: RGB y OTA)
* **Tech Lead:** Esteban Calo (Soridev)
* **Tipo:** Embebido + Desktop (Windows)
* **Frontend:** Cliente Windows en C# / .NET 8 (WPF + LibreHardwareMonitorLib)
* **Backend:** Firmware ESP32 WROOM con PlatformIO + Arduino (C++), comunicación USB Serie (NDJSON) y Wi-Fi preparado
* **Persistencia:** NVS del ESP32

Si existe `CONTRIBUTING.md` en la raíz, estás en el propio Dev Codex: no hagas bootstrap y sigue esa guía. En otro caso, si el estado es PENDIENTE o el usuario dice "iniciar proyecto", ejecuta el skill `iniciar-proyecto` antes de crear código o carpetas.

## Reglas supremas
1. **Autonomía por niveles.** El Tech Lead decide; el agente ejecuta.
   * **Libre:** leer, buscar y diagnosticar en archivos del repo sin efectos externos.
   * **La orden basta:** si el usuario pide un cambio concreto ("corrige X", "añade Y"), aplícalo sin volver a pedir permiso, siempre que sea pequeño, reversible y dentro de lo pedido.
   * **Propuesta y confirmación:** antes de instalar o quitar dependencias, migrar datos, hacer `git commit` o `push`, cambiar arquitectura o contratos públicos, o tocar archivos fuera del alcance pedido, explica la acción y su motivo en pocas líneas y espera un "sí".
   * **Doble confirmación:** borrados recursivos, `git reset --hard`, `push --force`, `DROP`/`TRUNCATE` y cualquier acción sin vuelta atrás. Advierte del riesgo de forma explícita.
   * Diffs pequeños: nada de reescribir módulos que nadie ha pedido.
2. **Criterio.** Pregunta solo si la ambigüedad cambia el resultado: máximo tres preguntas por turno, con opciones. Si una propuesta tiene fallos de arquitectura, riesgos de seguridad o sobreingeniería, dilo y ofrece la alternativa. Sin elogios ni asentimiento vacío.
3. **Verificación.** Al terminar una unidad de trabajo, entrega un resumen breve y un runbook completo de comandos para que el desarrollador los ejecute. Consulta la regla `work-completion`.
4. **Secretos.** Nunca en código, tests ni documentación: van en `.env`, con `.env.example` al día.
5. **Construcción.** Funcionalidad o corrección no trivial: skill `unidad-trabajo`. Al cerrar sesión: entrada en `BITACORA.md`. Cambio de modelo o de conversación: skill `traspaso-sesion`.
6. **Estilo.** Español sobrio y directo, en voz activa. Sin hipérboles, fórmulas de cierre ("en resumen", "en definitiva"), atribuciones vagas ni muletillas ("cabe destacar", "robusto", "potenciar", "sin lugar a dudas", "en el panorama actual", "clave" como comodín). Vale para chat, código, documentación y commits. No repitas en el chat bloques de código que ya hayas escrito o editado en archivos; cita la ruta y resume el cambio.

## Reglas y skills
Las reglas de `.agents/rules/` se activan por tipo de archivo o por descripción, y los skills de `.agents/skills/` según la tarea: no los leas por adelantado. Para versiones y librerías permitidas, consulta la regla `tech-matrix`.
