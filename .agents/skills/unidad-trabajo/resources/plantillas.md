# Plantillas SELC

## 00-tarea.md (Tipo B)
```markdown
> **Trazabilidad:** [Modalidad: Ágil] | [Estado: En Progreso]

# Tarea XXX: <título>

## 1. Objetivo y alcance
* **Problema:** <anomalía o necesidad>
* **Alcance:** <qué se modifica y qué queda fuera>

## 2. Decisión técnica
* **Enfoque:** <solución elegida>
* **Alternativa descartada:** <cuál y por qué>

## 3. Implementación
* **Archivos impactados:** <rutas>
- [ ] <tarea atómica>

## 4. Verificación
* **Comando o test:** `<comando>`
* **Salida esperada:** `<resultado>`
* **Salida real:** `<log o PASS>`
```

## 01-diseno.md
```markdown
> **Trazabilidad:** [Inicio de ciclo] | [Estado: En Debate] | [Siguiente: 02-justificacion.md ->]

# 01 — Diseño: <unidad>

## 1. Necesidad
## 2. Alcance
* **Dentro:**
* **Fuera:**
## 3. Requisitos
* **Funcionales:**
* **No funcionales:** <rendimiento, seguridad, compatibilidad>
## 4. Propuesta preliminar
```

## 02-justificacion.md
```markdown
> **Trazabilidad:** [<- Anterior: 01-diseno.md] | [Estado: Aprobado] | [Siguiente: 03-implementacion.md ->]

# 02 — Justificación: <unidad>

## 1. Problema
## 2. Riesgos
* **<riesgo>:** <impacto y mitigación>
## 3. Alternativas descartadas
* **<alternativa>:** <motivo técnico>
## 4. Decisión adoptada
## 5. Fuentes
```

## 03-implementacion.md
```markdown
> **Trazabilidad:** [<- Anterior: 02-justificacion.md] | [Estado: En Progreso] | [Siguiente: 04-pruebas.md ->]

# 03 — Implementación: <unidad>

## 1. Flujo técnico
## 2. Archivos impactados
* `ruta/archivo`: creación | modificación | eliminación
## 3. Checklist
- [ ] **Tarea 1:** <pequeña e independiente>
```

## 04-pruebas.md
```markdown
> **Trazabilidad:** [<- Anterior: 03-implementacion.md] | [Estado: Verificado y Cerrado] | [Fin de ciclo]

# 04 — Pruebas: <unidad>

| ID | Tipo | Escenario | Entrada | Salida esperada | Salida real | Veredicto |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| TEST-01 | Positiva | Camino feliz | <datos válidos> | <esperado> | <captura> | PASS |
| TEST-02 | Negativa | Fail-fast | <datos inválidos> | <excepción controlada> | <captura> | PASS |
```
