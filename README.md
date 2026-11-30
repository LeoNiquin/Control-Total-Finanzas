# NIQ STAR CHAIN AI

Plugin VST3/Standalone de procesamiento vocal de DOBLE N RECORDS.

## NIQ SMART ENGINE (100% integrado y sin dependencias externas)

Esta version ya no utiliza llama.cpp, Ollama, modelos GGUF, servidores locales, Internet ni claves API. El motor de reglas esta integrado en el propio plugin y funciona sin descargar componentes adicionales.

El usuario puede escribir instrucciones habituales en español para aplicar ajustes compatibles, por ejemplo:
- Mas brillante / menos brillante.
- Mas cuerpo / controlar graves.
- Controlar picos / mas compresion.
- Mas o menos reverb, eco sutil, mas calidez.
- Voz limpia y presets por genero musical.

Las instrucciones reconocidas modifican los parametros DSP internos. Las solicitudes de afinacion avanzada, eliminacion de ruido o respiraciones se identifican, pero el plugin informa cuando hace falta un VST especializado; no simula funciones que todavia no tiene.

## Funciones actuales y limites

- Procesamiento vocal integrado: EQ, compresion, saturacion, reverb, delay y limitador.
- Presets orientativos: balada pop, reggaeton, bachata, cumbia, EDM, huayno, salay y musica cristiana.
- Escaneo de plugins VST3 instalados.
- El motor de reglas interpreta un conjunto definido de instrucciones y ajusta los controles internos; no es un modelo conversacional generativo ni analiza semanticamente el audio.
- El escaner detecta plugins VST3; la carga y el procesamiento automatico de cadenas externas siguen siendo experimentales y dependen de la compatibilidad del plugin.
- No clona voces reales; los presets de artistas son referencias generales de estilo.

## Compilar

Requiere Windows con CMake, Visual Studio 2022 (C++ Desktop) y conexion a Internet durante la primera configuracion de CMake para descargar JUCE 8.0.6.
