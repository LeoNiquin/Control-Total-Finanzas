# NIQ STAR CHAIN AI

Plugin VST3/Standalone de procesamiento vocal de DOBLE N RECORDS.

## IA LOCAL (sin Ollama y sin clave de API)

Esta version utiliza exclusivamente IA local mediante llama.cpp. No incluye IA online ni solicita una clave de OpenAI.

### Instalacion automatica en Windows 11 x64

1. Descarga el ZIP del plugin desde la seccion Actions/Artifacts del repositorio e instala el VST3 como se indica en el paquete.
2. Haz doble clic en Start-NIQ-Local-AI.bat.
3. La primera vez, el instalador descarga una compilacion oficial de llama.cpp para Windows x64 y el modelo Qwen2.5 1.5B Instruct Q4_K_M (aprox. 986 MB).
4. Espera a que termine la descarga y aparezca el mensaje de inicio del servidor.
5. Deja abierta esa ventana mientras uses la IA dentro del plugin.

Los archivos se guardan en %APPDATA%\NIQ STAR CHAIN AI\. Las siguientes veces, el BAT reutiliza los archivos descargados y solo inicia el servidor. Se necesita Internet para la primera descarga; despues el motor y el modelo pueden funcionar sin Internet.

El modelo se descarga desde Hugging Face y se verifica mediante SHA-256 antes de usarse. El motor se descarga desde los lanzamientos oficiales de ggml-org/llama.cpp.

### Solucion de problemas

- Si Windows muestra SmartScreen, comprueba que ejecutas el archivo del repositorio oficial y selecciona Mas informacion > Ejecutar de todas formas solo si confias en el origen.
- Si la descarga se interrumpe, vuelve a ejecutar el BAT. Si el archivo del modelo quedo incompleto, el instalador lo detectara y pedira descargarlo otra vez.
- Si el servidor no inicia por falta de memoria, cierra programas pesados e intenta nuevamente.
- El servidor escucha solo en 127.0.0.1:8080 (solo en este equipo).

## Estado real de las funciones

- Procesamiento vocal integrado: EQ, compresion, saturacion, reverb, delay y limitador.
- Presets de voz orientativos.
- Escaneo de plugins VST3 instalados: detecta y lista plugins; todavia no los carga ni los procesa dentro de un rack.
- La IA actual interpreta instrucciones y modifica los parametros DSP integrados. Todavia no analiza directamente el audio ni controla plugins externos automaticamente.
- No clona voces reales; los presets de artistas son referencias de estilo generales.
