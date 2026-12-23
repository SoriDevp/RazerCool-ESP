---
trigger: model_decision
description: "Aplica al escribir, modificar o revisar código en cualquier lenguaje: arquitectura, manejo de errores, verificación, nombres, comentarios y documentación de API."
---

# Clean Code Universal

## Arquitectura
- Separa la lógica de negocio de HTTP, persistencia y UI.
- Cada módulo o función debe tener una responsabilidad observable y un motivo de cambio claro.
- Evita dependencias circulares y acoplamiento a detalles de infraestructura.

## Errores
- No uses `catch` vacío ni captures una excepción solo para registrarla sin relanzarla o convertirla.
- Valida precondiciones en la frontera del sistema.
- Ante estado inválido o error irrecuperable, falla de inmediato con una excepción o error de dominio descriptivo.
- Modela errores de negocio previsibles como valor —por ejemplo, `Result`— cuando el lenguaje lo permita.
- Usa excepciones para fallos inesperados o de programación.
- No devuelvas `null` o `undefined` para ocultar un fallo; usa un tipo explícito de ausencia cuando forme parte del contrato.

## Verificación
- Al final de una implementación, módulo o endpoint, indica el test o comando exacto para verificarlo.
- No ejecutes comandos que modifiquen archivos, dependencias, bases de datos o estado del sistema salvo petición expresa.

## Nombres y comentarios
- Usa nombres autoexplicativos en inglés; conserva los términos de dominio del negocio cuando aporten claridad.
- Usa `camelCase` para variables y funciones; `PascalCase` para clases, componentes e interfaces.
- Comenta solo decisiones no evidentes: reglas de negocio atípicas, algoritmos complejos o restricciones externas.
- No dejes código muerto comentado.

## Documentación
- Documenta API pública exportada, utilidades compartidas y algoritmos complejos.
- No documentes funciones privadas triviales ni repitas tipos evidentes.
- Usa un resumen de una o dos líneas; añade `@param` solo con restricciones de negocio y `@returns` solo con casos frontera relevantes.
- Documenta excepciones controladas relevantes; no documentes excepciones técnicas genéricas.