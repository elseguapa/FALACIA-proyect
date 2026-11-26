# Falacia

Plugin multi-efecto **VST3 para Windows (64 bits)**, pensado para FL Studio. Inspirado en el concepto de Elixir Plus (Midilatino): 8 efectos, un solo knob por efecto.

## Efectos

| Knob | Qué hace |
|---|---|
| **Shaper** | EQ tilt: negativo = más graves/oscuro, positivo = más brillante |
| **Warmth** | Saturación analógica suave |
| **Bit Crash** | Reducción de bits y de frecuencia de muestreo |
| **Chorus** | Chorus estéreo de 2 voces |
| **Autopan** | Paneo automático sincronizado al tempo del proyecto |
| **Delay** | Delay estéreo (1/8 y 1/8 con puntillo) sincronizado al tempo |
| **Reverb** | Reverb de sala |
| **Air** | Brillo en agudos + algo de ancho estéreo |
| **Mix / Output** | Mezcla seco/húmedo y volumen de salida |

Todos los knobs empiezan en 0 (el plugin es transparente hasta que muevas algo). Doble clic en un knob lo devuelve a su valor por defecto.

## Compilar (automático en GitHub)

1. Sube este proyecto a un repositorio de tu cuenta de GitHub.
2. Ve a la pestaña **Actions**: el workflow *Build Falacia (Windows VST3)* se ejecuta solo en cada push (o a mano con *Run workflow*).
3. Al terminar, descarga el artefacto **Falacia-Windows-VST3** (contiene `Falacia.vst3`).
4. Para publicar una release descargable: `git tag v1.0.0 && git push --tags`.

## Instalar en FL Studio

1. Copia la carpeta `Falacia.vst3` a `C:\Program Files\Common Files\VST3\`.
2. En FL Studio: **Options → Manage plugins → Find installed plugins**.
3. Carga *Falacia* desde el menú de efectos de un canal del mixer.

## Compilar en local (opcional)

Requiere Visual Studio 2022 (carga de trabajo C++) y CMake 3.22+:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## Personalizar la estética

Todos los colores están en el namespace `theme` de `Source/PluginEditor.h`.
