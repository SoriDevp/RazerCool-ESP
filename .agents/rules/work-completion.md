---
trigger: model_decision
description: "Aplica al finalizar una unidad de trabajo, corrección, funcionalidad, migración, tarea de un checklist o cambio solicitado por el usuario."
---

# Cierre de unidad de trabajo

## Respuesta final

Al terminar una unidad, entrega una respuesta breve y operativa:

- Máximo 10 líneas de resumen.
- Indica qué se ha hecho y qué queda pendiente, si aplica.
- No repitas el checklist completo ni expliques de nuevo el diseño.
- No incluyas conclusiones genéricas ni resúmenes largos.
- No repitas bloques de código ya escritos o editados; cita la ruta y resume el cambio.
- No enumeres archivos modificados; el desarrollador puede verlo en el editor o con Git.
- Si hubo decisiones relevantes, menciónalas en una línea cada una.

## Runbook de verificación

Después del resumen, entrega un único bloque de comandos listo para copiar y ejecutar.

Incluye todos los pasos necesarios para dejar el proyecto en un estado verificable, en este orden cuando aplique:

1. Instalar o sincronizar dependencias.
2. Generar o construir paquetes compartidos.
3. Ejecutar migraciones de base de datos.
4. Compilar o construir la API, la web y los demás proyectos afectados.
5. Ejecutar lint y formato, si el proyecto los usa.
6. Ejecutar tests afectados o la suite completa, según el alcance del cambio.
7. Ejecutar comandos Git necesarios: commit, merge y push, según la regla `git-workflow`.

No ejecutes los comandos salvo que el usuario lo pida expresamente.

## Reglas del runbook

- Usa comandos exactos, secuenciales y copiables.
- No omitas un paso necesario porque parezca obvio.
- No incluyas pasos que no aplican al cambio.
- Si un paso depende de una decisión del usuario —por ejemplo, migración destructiva o push—, indícalo antes del comando.
- Si el cambio no afecta a tests, compilación o migraciones, no los incluyas.
- Si hay varios proyectos —API, web, shared—, incluye los comandos de cada uno en el orden correcto.
- Si el proyecto usa PowerShell, usa sintaxis compatible con PowerShell.

## Ejemplo de formato

```text
Resumen:
- Añadido endpoint de productos.
- Pendiente: revisar permisos de administrador.

Comandos:
npm ci
npm run build --workspace shared
npm run build --workspace api
npm run test --workspace api
```