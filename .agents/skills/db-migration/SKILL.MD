---
name: db-migration
description: Crea o revisa migraciones de base de datos. Úsalo al modificar esquemas, datos, índices, restricciones o políticas de acceso.
---

# Migraciones

- No modifiques una migración ya aplicada.
- Crea una migración nueva para cada cambio de esquema.
- Incluye operación inversa cuando sea posible.
- No ejecutes migraciones destructivas sin confirmación explícita.
- Indica los comandos necesarios para aplicar y revertir.
- No incluyas secretos ni datos reales.