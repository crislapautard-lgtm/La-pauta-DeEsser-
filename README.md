# LA PAUTA DeEsser PRO

Plugin VST3 x64 para Windows, desarrollado con JUCE 8 y CMake.

## Diseño
La interfaz inicia en **189 × 189 px** (aproximación de 5 × 5 cm a 96 DPI) y permite redimensionado. Panel metálico compacto inspirado en la referencia: Threshold, Frequency, Atten, medidores de entrada/reducción, Split/Wide, Listen, Bypass, Release, Output y selector de presets.

## Procesamiento y controles
- Detector dinámico de sibilancia centrado en Frequency.
- Modo Split: atenúa la banda detectada; modo Wide: atenúa la señal completa según la detección.
- Threshold: -80 a 0 dB.
- Frequency: 2–16 kHz.
- Atten: 0–24 dB de reducción máxima.
- Release: 20–500 ms.
- Output: -12 a +12 dB.
- Listen para monitorizar la banda detectora; Bypass; parámetros guardados en el proyecto del DAW.
- 12 presets de fábrica: voces naturales, suaves, brillantes, femenina/masculina, rap/dembow, S fuerte, podcast, locución, voz comprimida, doblajes y master suave.

## Compilar
Requisitos: Windows 10/11 x64, Visual Studio 2022 con workload C++, CMake 3.22 o superior y conexión a Internet durante la primera configuración para descargar JUCE 8.0.8.

```powershell
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
```

Salida: `build/LaPautaDeEsser_artefacts/Release/VST3/La Pauta DeEsser.vst3`.

GitHub Actions compila automáticamente en cada push a `main` y publica el VST3 como artifact. El instalador Inno Setup está en `installer/LaPautaDeEsser.iss`; compílalo con Inno Setup 6 después de generar el VST3.

## Estado de validación
El código y el pipeline inicial están preparados, pero el plugin aún debe pasar una compilación real y pruebas en REAPER: comprobar detección con voces reales, que Listen y Split/Wide suenen correctamente, automatización, estabilidad y consumo en equipos modestos. Los presets son puntos de partida, no ajustes universales. No se debe considerar final hasta que GitHub Actions compile correctamente y se escuche en el DAW.

## Licencias
JUCE se incorpora mediante FetchContent y conserva sus propios términos de licencia. Revisa los términos de JUCE antes de distribuir binarios.
