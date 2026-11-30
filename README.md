# NIQ STAR CHAIN AI

Plugin VST3/Standalone de procesamiento vocal de DOBLE N RECORDS.

## Modos de IA

- **IA ONLINE:** usa la API de OpenAI y requiere una API key propia. El uso de la API puede generar cargos en la cuenta del usuario.
- **IA LOCAL:** usa el servidor compatible con OpenAI de **llama.cpp** en `http://127.0.0.1:8080`. No usa Ollama y no necesita Internet una vez descargados el runtime y el modelo GGUF.

## Preparar IA LOCAL en Windows

1. Descarga una compilación de Windows de llama.cpp desde [llama.cpp Releases](https://github.com/ggml-org/llama.cpp/releases).
2. Descarga un modelo conversacional en formato GGUF desde un proveedor confiable. Un modelo cuantizado Q4 suele ocupar menos espacio que uno de precisión completa.
3. Crea estas carpetas dentro de `%APPDATA%\\NIQ STAR CHAIN AI\\`:
   - `runtime` — coloca aquí `llama-server.exe` y las DLL que vienen con él.
   - `models` — coloca aquí tu archivo `.gguf`.
4. Ejecuta `Start-NIQ-Local-AI.bat` desde el repositorio. El script busca el primer modelo GGUF y arranca el servidor local. También puedes iniciarlo manualmente con CMD:

```bat
llama-server.exe -m "C:\ruta\a\tu-modelo.gguf" --host 127.0.0.1 --port 8080 --ctx-size 4096
```

5. Deja abierta la ventana del servidor mientras uses el modo IA LOCAL en NIQ STAR CHAIN AI.

El plugin envía las instrucciones a llama.cpp y aplica los valores recibidos a sus controles internos. El motor local y el archivo GGUF son componentes separados; esta versión del plugin no los instala ni descarga automáticamente.

## Estado de funciones

- Procesamiento vocal integrado: EQ, compresión, saturación, reverb, delay y limitador.
- Presets de voz orientativos.
- Escaneo de plugins VST3 instalados: detecta y lista plugins; todavía no los carga ni los procesa dentro de un rack.
- La IA actual modifica los parámetros DSP integrados. Todavía no analiza directamente el audio ni controla plugins externos.
