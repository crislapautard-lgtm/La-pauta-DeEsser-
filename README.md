# LA PAUTA DeEsser PRO

Plugin VST3 x64 para Windows, desarrollado con JUCE 8 y CMake.

## Diseño
Interfaz basada en la referencia del DeEsser clásico, con proporción fija (1308 × 1181) y redimensionable; inicia en 480 × 433 px.
- **Izquierda:** selector Audio (Split / Wide), Frequency, SideChain (HighPass / BandPass) y Monitor (Audio / S Chain).
- **Centro:** fader Threshold con valor, medidor azul de energía del SideChain y medidor rojo de atenuación (Atten), con sus valores numéricos.
- **Derecha:** dos medidores de Output (L y R) con valores en tiempo real.
- **Inferior:** franja oscura con el nombre LA PAUTA DeEsser, más presets, Release, Range, Output y Bypass.

## Procesamiento
- El SideChain filtra la señal (HighPass de 24 dB/oct o BandPass), un detector de energía mide el nivel y la atenuación se aplica con curva dinámica real.
- **Wide:** atenúa toda la señal. **Split:** cruce Linkwitz-Riley 4 en Frequency y atenúa solo la banda alta.
- Monitor S Chain: escucha la señal del SideChain. Detección enlazada en estéreo.
- Threshold −80 a 0 dB, Frequency 2–16 kHz, Range 0–24 dB, Release 20–500 ms, Output ±12 dB.
- 12 presets de fábrica. El procesamiento está en `Source/DeEsserDSP.h` y se prueba con `tests/dsp_test.cpp`.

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
