---
trigger: model_decision
description: "Aplica al diseñar o implementar hashing de contraseñas, cifrado, firmas, tokens JWT, claves criptográficas o almacenamiento seguro de datos sensibles."
---

# Criptografía y Hashing

## Hashing de contraseñas

- Usa Argon2id para hashing de contraseñas.
- No uses MD5, SHA-1, SHA-256 solo, ni bcrypt salvo que sea una restricción del proyecto.
- Usa parámetros de trabajo adecuados y documentados.
- No almacenes contraseñas en claro ni hashes reversibles.

## Cifrado

- Usa cifrado autenticado: AES-GCM.
- No uses ECB ni modos no autenticados.
- Genera IV/nonce únicos por mensaje.
- No reutilices claves entre propósitos distintos.
- Usa librerías estándar; no implementes primitivas criptográficas propias.

## Tokens y firmas

- Usa JWT solo cuando el caso lo requiera.
- Define algoritmo, expiración, audience e issuer.
- No almacenes secretos en payloads de JWT.
- Usa claves asimétricas para firmar cuando el verificador no deba poder firmar.

## Claves

- Genera claves con un CSPRNG.
- Rota claves comprometidas o expuestas de inmediato.
- No reutilices la misma clave para cifrado, firma y derivación.