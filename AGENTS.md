# Instrucciones para agentes

<!-- carpediem:inicio -->
## Tareas pendientes

Las tareas pendientes de este repo son issues de GitHub con la etiqueta `carpediem`.
[Carpe Diem](https://github.com/ericmargay/organizer) las reúne con las de otros repos y las ordena por importancia.

**Para ver qué sigue**

```sh
gh issue list --repo ericmargay/praxiboscopic --label carpediem
```

**Para anotar una tarea**

1. Busca antes si ya existe: `gh issue list --repo ericmargay/praxiboscopic --search "<palabras clave>"`.
2. Si no existe, créala con la etiqueta y un título que empiece con un verbo:

   ```sh
   gh issue create --repo ericmargay/praxiboscopic --label carpediem --title "<verbo y qué>" --body "<por qué importa y cuándo estará hecha>"
   ```

   Si quieres que Carpe Diem conozca su prioridad, su tamaño o de dónde salió, añade al final del cuerpo un bloque Task Spec
   ([formato](https://github.com/ericmargay/organizer/blob/main/docs/task-spec.md)).
3. Si vas a crear más de tres tareas a la vez, muéstrale primero la lista a la persona y espera su confirmación.

**Al trabajar**

- Marca los TODO del código que correspondan a una tarea con `carpediem:<id>`, el id de su Task Spec.
- Cierra lo terminado desde el commit o el Pull Request con `Closes #<número>`.
- Al terminar la sesión, di qué quedó pendiente y anótalo si no existe.
<!-- carpediem:fin -->
