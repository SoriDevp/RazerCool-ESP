---
name: react-guide
description: Crea y revisa componentes React 19 con TypeScript, custom hooks, contextos seguros y estado inmutable. Úsalo al crear o refactorizar componentes, hooks, providers o lógica de UI de cliente en proyectos React.
---

# React 19 + TypeScript

Las normas obligatorias están en `react-standards`. Esta skill aporta plantillas y verificación; no repite las reglas.

## Plantillas

Lee únicamente la plantilla necesaria para la tarea:

- Componente con props y eventos: `resources/componente-props.md`
- Estado reutilizable: `resources/custom-hook.md`
- Contexto con provider y hook seguro: `resources/contexto-seguro.md`

No cargues varias plantillas “por si acaso”. Si la tarea requiere más de una, lee solo las secciones imprescindibles.

## Comprobación antes de cerrar

- La lógica compleja vive en un custom hook.
- El estado es inmutable.
- No se usa `useEffect` para datos derivables de props o estado.
- Los contextos validan que se usan dentro de su `Provider`.
- Las listas usan una `key` estable.
- Los comandos de verificación definidos por el proyecto se han ejecutado.

## Verificación

Ejecuta solo los comandos definidos por el proyecto. Si no existen scripts específicos, usa:

```powershell
npx tsc --noEmit
npm run lint
npx vitest run
npm run build
```