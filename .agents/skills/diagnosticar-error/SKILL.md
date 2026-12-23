---
name: diagnosticar-error
description: Diagnostica un fallo, bloqueo, excepción o resultado vacío mediante análisis local y de solo lectura. Comienza por el archivo, función, endpoint o test indicado por el usuario, evita explorar el repositorio y propone una corrección verificable sin aplicarla. Úsalo cuando el usuario pida “diagnosticar error”, “analiza esta acción”, “no devuelve datos”, “identifica qué error impide que se ejecute”, “analisis-errores-accion” o “diagnosticar-error”.
---

# Diagnosticar error

Analiza el fallo indicado en modo de solo lectura. No modifiques archivos, no ejecutes comandos que alteren el sistema y no crees planes, informes ni artefactos.

## Alcance obligatorio

Comienza exclusivamente por el archivo, clase, función, endpoint, consulta, test o componente indicado por el usuario. Si el usuario proporciona un error, traza de ejecución, payload, URL o identificador, úsalo como evidencia principal.

No busques ni leas archivos adicionales “por si acaso”. Amplía el alcance solo cuando una evidencia concreta —import, llamada, mensaje de error, test fallido o dependencia directa— demuestre que la causa puede estar en otro archivo.

Antes de leer un archivo fuera del alcance inicial, indica brevemente:
1. Qué archivo necesitas leer.
2. Qué hipótesis concreta quieres confirmar o descartar.
3. Por qué no puedes resolverlo con la evidencia disponible.

Espera la confirmación del usuario antes de ampliar el alcance, salvo que el archivo adicional haya sido mencionado explícitamente por el usuario.

## Análisis

Distingue siempre:
- Síntoma observable: error, excepción, resultado vacío, timeout, estado HTTP o comportamiento incorrecto.
- Causa raíz técnica: condición, valor, consulta, configuración, orden de ejecución o suposición que lo provoca.
- Evidencia: fragmento concreto del código, log, test o traza que lo demuestra.

No presentes una causa como cierta si solo es una hipótesis. Si hay varias causas posibles, ordénalas por probabilidad, indica qué evidencia las distinguiría y pregunta qué información puede obtener el usuario.

## Propuesta

Propón como máximo una corrección principal. Indica el archivo y la ubicación aproximada, explica el cambio y muestra solo el fragmento mínimo necesario o un diff corto.

Propón una verificación concreta: test, comando de compilación, petición de prueba, caso manual o log que confirmará la corrección. No ejecutes nada que modifique archivos, dependencias, bases de datos o estado del sistema.

## Pausa

Termina esperando confirmación explícita antes de aplicar cualquier cambio. No apliques el arreglo en el mismo turno.