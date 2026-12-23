---
name: api-contract
description: Define o revisa contratos de API antes de implementar endpoints. Úsalo al añadir, modificar o consumir endpoints HTTP.
---

# Contrato de API

Antes de implementar, define:

- Método, ruta y propósito.
- Parámetros, cuerpo y respuesta.
- DTOs de entrada y salida.
- Códigos de error y formato `ProblemDetail`.
- Validaciones y permisos.
- Cambios incompatibles, si existen.

No implementes un endpoint sin contrato claro. No expongas entidades JPA ni detalles internos.