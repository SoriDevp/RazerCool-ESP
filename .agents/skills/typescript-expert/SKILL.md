---
name: typescript-expert
description: Configura, implementa y verifica TypeScript 5.x estricto. Úsalo al crear utilidades o módulos TypeScript, configurar tsconfig, modelar tipos de dominio, validar datos externos con Zod, implementar Result o eliminar `any` y aserciones inseguras.
---

# TypeScript Expert

Las normas obligatorias están en `typescript-standards`. Esta skill aporta configuración, recetas y verificación; no repite las reglas.

## Configuración

Usa la plantilla adecuada; no añadas flags que `strict` ya activa.

- Node o librería: `resources/tsconfig.node.json` — `NodeNext`
- Frontend con Vite: `resources/tsconfig.vite.json` — `bundler`, `react-jsx`

## Recetas

Lee únicamente el archivo necesario para la tarea:

- Validar datos externos: `resources/zod-validacion.md`
- Modelar estados excluyentes: `resources/uniones-discriminadas.md`
- Manejar errores previsibles: `resources/result-errores.md`
- Define closed constants: use the `typescript-standards` rule

## Verificación

Ejecuta solo los comandos definidos por el proyecto. Si no existen scripts definidos, usa:

```powershell
npx tsc --noEmit
npx vitest run
```

Para ejecutar un script puntual, usa `npx tsx <ruta>` solo si el proyecto ya lo utiliza.

