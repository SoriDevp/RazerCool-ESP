---
trigger: model_decision
description: "Aplica al manejar credenciales, tokens, claves de API, cadenas de conexión, archivos .env o datos sensibles."
---

# Seguridad y Secretos

## Principio

- Prohibido escribir claves de API, tokens JWT, contraseñas, claves privadas o cadenas de conexión en código, tests o documentación.
- Todo valor que varíe por entorno vive en variables de entorno (`.env`).
- `.env` nunca se versiona; debe figurar en `.gitignore`.
- Al añadir, cambiar o quitar una variable, actualiza `.env.example` en el mismo cambio, con nombres representativos y valores de muestra seguros.

## Acceso y rotación

- No expongas secretos en logs, errores, respuestas HTTP o documentación.
- No uses secretos en código de cliente.
- Rota credenciales comprometidas o expuestas de inmediato.
- No reutilices la misma clave para múltiples propósitos.
- Usa un gestor de secretos cuando el proyecto lo requiera; no inventes uno propio.