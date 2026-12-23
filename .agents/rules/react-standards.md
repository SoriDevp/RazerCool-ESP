---
trigger: model_decision
description: "Aplica al crear, modificar o revisar código de frontend en Next.js/React: organiza el código por funcionalidades (features), no por tipo técnico ni por páginas. Cada feature agrupa sus componentes, hooks, API, tipos, utilidades y tests. Usa shared/ solo para código reutilizable entre features."
---

# Arquitectura por features

## Principio

Organiza el frontend por funcionalidades de negocio, no por tipo técnico ni por páginas.

Cada feature vive en su propio directorio:

```text
src/features/<feature>/
```

Ejemplos de features:

- `products`
- `orders`
- `customers`
- `auth`

## Estructura por feature

```text
src/features/<feature>/
  components/
  hooks/
  api/
  types/
  lib/
  __tests__/
```

- `components/`: componentes específicos de la feature.
- `hooks/`: hooks específicos de la feature.
- `api/`: llamadas a API específicas de la feature.
- `types/`: tipos específicos de la feature.
- `lib/`: utilidades específicas de la feature.
- `__tests__/`: tests de la feature.

## Rutas Next.js

Las rutas viven en `src/app/`, pero la lógica de la feature vive en `src/features/<feature>/`.

```text
src/app/products/page.tsx
src/features/products/components/ProductCard.tsx
src/features/products/hooks/useProducts.ts
```

La página en `app/` es fina: importa y compone lo que vive en `features/`.

## Shared

Usa `src/shared/` solo para código reutilizable entre dos o más features.

```text
src/shared/
  ui/
  lib/
  types/
```

No pongas en `shared/` algo que solo usa una feature.

## Regla de decisión

- Si solo lo usa una feature, va dentro de esa feature.
- Si lo usan dos o más features, sube a `shared/`.
- Si es una ruta, va en `app/`.
- Si es lógica de negocio, va en `features/<feature>/`.