# KO FX (pantalla FX) - versión inicial

## Obtener el instalador
1. Crea un repositorio en GitHub y sube el CONTENIDO de esta carpeta (incluida `.github`).
2. Pestaña Actions > "KO FX Windows" > Run workflow.
3. Descarga el artefacto KOFX-Setup y ejecuta el .exe.
4. FL Studio: Options > Manage plugins > Find installed plugins. KO FX va en un canal del mixer.

Compilación local: Visual Studio 2022 + CMake: `cmake -B build -A x64` y `cmake --build build --config Release`.

## Uso
Activa cada efecto, ajusta A, B, MIX y Modo. GENERATE carga un preset al azar. GUARDAR/ABRIR usan archivos .kofx.

| Efecto | A | B |
|---|---|---|
| Distortion / Drive | ganancia | atenuación |
| Compressor | umbral | ganancia / release |
| Reverb | tamaño | damping |
| Chorus | profundidad | velocidad |
| Delay | feedback | filtrado |
| Filter | corte | resonancia |
| Stutter | corte del fragmento | - |
| Resample | reducción de muestreo | reducción de bits |
| Movement | profundidad | velocidad |
| Freeze | longitud | - |
| Gate | cierre | suavizado |
| Tape Stop | curva | - |
| Pitch | -12 a +12 st | tamaño de grano |
