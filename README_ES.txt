NIQ STAR CHAIN AI - paquete inicial para compilación en la nube

Este proyecto genera una primera versión VST3 con controles de entrada, threshold, ratio, reverb y salida. El procesamiento es local. Esta versión inicial NO incluye todavía el asistente de IA online ni ha sido compilada/probada en FL Studio.

COMPILAR SIN INSTALAR VISUAL STUDIO EN TU PC:
1. Crea una cuenta gratuita en https://github.com/ si no tienes una.
2. Crea un repositorio nuevo llamado NIQ-STAR-CHAIN-AI.
3. Sube el contenido de esta carpeta al repositorio (incluida la carpeta .github).
4. En GitHub abre Actions > Build NIQ STAR CHAIN AI VST3 > Run workflow.
5. Cuando termine en verde, abre la ejecución y descarga el artefacto NIQ-STAR-CHAIN-AI-VST3.
6. Extrae el ZIP y copia la carpeta .vst3 a C:\Program Files\Common Files\VST3.
7. En FL Studio: Options > Manage plugins > Find installed plugins.

Nota: GitHub Actions compila el proyecto usando un runner Windows remoto. Se requiere conexión a Internet para descargar JUCE durante la configuración.
