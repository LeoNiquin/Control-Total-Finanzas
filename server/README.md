# NIQ STAR CHAIN AI - servicio de IA online

Este Worker es el backend seguro previsto para conectar el VST3 con OpenAI sin guardar
la clave de OpenAI dentro del plugin ni pedirla al usuario final.

## Estado

- Backend de referencia creado; aun no esta desplegado.
- El VST3 todavia no consume este endpoint.
- No hay una URL de servicio activa ni credenciales configuradas.
- La IA local del plugin sigue funcionando como alternativa mientras tanto.

## Despliegue

1. Crear un Worker en Cloudflare y publicar `worker.js`.
2. Crear un namespace KV y vincularlo al Worker con el nombre `AI_LIMITS`.
3. Configurar los secretos `OPENAI_API_KEY` y `NIQ_CLIENT_TOKEN`.
4. Opcional: configurar `OPENAI_MODEL` con un modelo habilitado en la cuenta.
5. Probar `POST /v1/chain/plan` con autorizacion Bearer y un JSON con `prompt` y `plugins`.

No publicar el token de acceso ni la clave de OpenAI en GitHub. La clave OpenAI solo debe
existir como secreto del Worker. El token de cliente es una proteccion inicial; antes de
distribuir el plugin publicamente debe sustituirse por un sistema de activacion/licencias
por instalacion y controles de abuso mas robustos.

## Contrato del endpoint

Entrada:
- `prompt`: instruccion del usuario (maximo 2000 caracteres).
- `plugins`: catalogo local de plugins y parametros disponibles.

Salida:
- `plan.summary`: explicacion breve.
- `plan.slots`: maximo cinco espacios.
- Cada parametro usa `parameterId` y `normalizedValue` entre 0 y 1.

El plugin debe validar cada ID contra su catalogo local antes de aplicar cualquier cambio.
Nunca ejecutar solicitudes de red en el hilo de audio.
