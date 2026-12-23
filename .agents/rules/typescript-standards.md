---
trigger: glob
globs: "**/*.ts, **/*.tsx, **/tsconfig*.json"
description: "Estándares de TypeScript: tipado estricto, validación en runtime y módulos."
---

# Estándares TypeScript

## Tipado

- Usa `"strict": true` obligatorio.
- Evita `any`; usa `unknown` con type guards o esquemas de validación.
- Evita `as Tipo` y el operador `!`; si es inevitable, justifícalo en un comentario.
- Modela estados complejos con uniones discriminadas.
- Usa objetos `as const` en lugar de `enum` cuando el conjunto sea estático.
- Prefiere utilidades nativas (`Record`, `Pick`, `Omit`, `Readonly`) a interfaces duplicadas.

## Frontera en runtime

- Valida con Zod o Valibot todo dato externo: HTTP, variables de entorno, CLI y archivos.
- No tipa una respuesta externa solo con `as Tipo`; valida y transforma.
- Usa `unknown` como tipo de entrada y valida antes de usar.

## Módulos y errores

- Usa `"verbatimModuleSyntax": true`.
- Importa tipos con `import type { ... }`.
- Usa `Result<T, E>` para errores de dominio previsibles.
- Usa excepciones para fallos inesperados y precondiciones.