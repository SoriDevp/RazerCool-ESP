---
trigger: model_decision
description: "Aplica al preparar el cierre de una unidad de trabajo en Git: crea un bloque completo de comandos para que el usuario cree o cambie a una rama local, haga commit, fusione en develop y publique develop. No ejecutes commit, merge ni push."
---

# Flujo Git

## Ramas

- `main` y `develop` son las únicas ramas remotas.
- Las ramas de trabajo son locales y no se publican.
- No hagas commits directos en `main` ni `develop`.
- Usa prefijos: `feature/`, `fix/`, `refactor/`, `chore/`, `docs/`, `test/`.

## Commits

Usa el formato:

```text
tipo(alcance): descripción
```

Escribe la descripción en español, en minúsculas tras el prefijo y en presente imperativo.

Tipos permitidos:

- `feat`: nueva funcionalidad o cambio observable.
- `fix`: corrección de un defecto.
- `refactor`: cambio interno sin alterar comportamiento observable.
- `chore`: mantenimiento, dependencias, configuración o tooling.
- `docs`: documentación.
- `test`: pruebas.

## Entrega de comandos

No ejecutes `git commit`, `git merge` ni `git push`.

Al cerrar una unidad, entrega un único bloque de comandos listo para copiar y ejecutar. Incluye todos los pasos necesarios: actualizar `develop`, crear o cambiar a la rama local, añadir archivos, commit, volver a `develop`, fusionar y publicar `develop`.

Usa este patrón:

```powershell
git switch develop
git pull --ff-only

git switch -c <tipo>/<nombre-kebab>

git add <archivo1> <archivo2>

git commit -m "<tipo>(<alcance>): <descripción>"

git switch develop
git pull --ff-only
git merge --no-ff <tipo>/<nombre-kebab>

git push origin develop
```

Si la rama ya existe, sustituye la creación por:

```powershell
git switch <tipo>/<nombre-kebab>
```

No uses `git add .` salvo que el usuario lo solicite expresamente. Enumera solo los archivos realmente modificados para esta unidad.

No hagas push de la rama de trabajo salvo que el usuario lo solicite expresamente.