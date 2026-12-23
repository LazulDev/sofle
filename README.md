# Sofle

Eyelash Sofle Keyboard ZMK Wireless

## Hardware

- Placa base **nice!nano** nRF52840
- Pantallas **nice!view** en ambas mitades.
- Lado izquierdo: perilla con **encoder giratorio y pulsación**.
- Lado derecho: **cruceta direccional con pulsación**.

## Mapa de teclas

En las teclas de escritura, el carácter central corresponde a una pulsación normal. Los símbolos adicionales indican qué se escribe con **Shift** (arriba) o con **Opción / Alt** (abajo).

![Keymap](./keymap-drawer/eyelash_sofle.svg)

La flecha discontinua que atraviesa una línea indica una tecla transparente. La pulsación pasa a las capas activas inferiores hasta encontrar una asignación.

En la capa **Config**, pulsa la tecla de la bombilla con una A si la iluminación se ve blanca. Restaura la saturación al 100 % y fija el tono en 90° y el brillo en el 40 %. Después puedes recorrer los colores con ↑ y ↓.

### Cambiar de distribución

Deja **Español ISO** como fuente de entrada en macOS. Mantén pulsado el pulgar derecho junto a Espacio para abrir **Config** y pulsa una de estas posiciones de la fila numérica.

| Posición | Distribución |
| --- | --- |
| **7** | **WRITE(ISO)** · QWERTY español |
| **8** | **WRITE(C)** · Colemak con Ñ encima de O y acento español |
| **9** | **WRITE(D)** · Dvorak-ES de Ignacio Fernández Galván |

La distribución seleccionada sigue activa al soltar el pulgar. La pantalla izquierda muestra **WRITE** en las tres distribuciones. En la derecha, debajo de **BAT**, aparece **ISO**, **COLEMAK** o **DVRAK**. Al reiniciar el teclado se vuelve a la distribución ISO. Desde las tres distribuciones, el pulgar izquierdo abre **Symbols** y el derecho abre **Config**.

### Atajos de reinicio y flasheo

Mantén pulsada **CAPA** (`Config`), la tecla del pulgar derecho junto a Espacio. Sin soltarla, pulsa **RESET** o **BOOT** en el borde exterior de la mitad que quieras reiniciar.

```text
       Mitad izquierda                Mitad derecha
   [  ][  ][  ][  ][  ][  ]    [  ][  ][  ][  ][  ][  ]
   [  ][  ][  ][  ][  ][  ]    [  ][  ][  ][  ][  ][  ]
[RESET][  ][  ][  ][  ][  ]    [  ][  ][  ][  ][  ][RESET]
[BOOT ][  ][  ][  ][  ][  ]    [  ][  ][  ][  ][  ][BOOT ]
           [  ][  ][  ][  ][  ]    [CAPA][  ][  ][  ][  ]
```

- **RESET** (`&sys_reset`) reinicia la mitad con el firmware instalado. Ocupa la posición de **Caps Lock** a la izquierda y del **acento** (`´`) a la derecha.
- **BOOT** (`&bootloader`) abre el gestor de arranque para cargar un nuevo `.uf2`. Está justo debajo de RESET, en **Shift izquierdo** o **¡/¿**.

Cada atajo actúa solo sobre la mitad donde lo pulsas. El reinicio normal conserva los emparejamientos Bluetooth y la configuración guardada.

## Iluminación RGB

Cada mitad tiene 7 LED RGB y cada uno ilumina una columna entera. Mientras Caps Lock está activo, la columna exterior izquierda (Esc, Tab, Caps Lock y Shift) se ilumina en blanco y el resto mantiene el efecto elegido. Con la iluminación RGB apagada se enciende solo esa columna y, al desactivar Caps Lock, los LED vuelven a quedarse sin alimentación.

## Pantallas

Cada mitad muestra su propio porcentaje de batería y un icono de la salida activa (USB o BLE). En BLE, el icono muestra ondas cuando el perfil activo está sin emparejar, aparece tachado cuando está emparejado pero desconectado y muestra el símbolo de Bluetooth cuando está conectado. La izquierda indica también el perfil activo (del 1 al 5) y la capa.

Para cambiar de vista, mantén pulsada **CAPA** y pulsa la tecla indicada. Cada toque avanza una vista.

| Pantalla | Teclas en Config | Vistas en orden |
| --- | --- | --- |
| Izquierda | **B** | Bongo Cat, More, número y gráfica |
| Derecha | **N** | Cristal giratorio, gato, cabeza 3D, astronauta, Pikachu y logo LazulDev con cursor parpadeante |

La izquierda recuerda la vista al reiniciar. La gráfica usa una escala de **0 a 80 WPM** y recoge una muestra por segundo durante 24 segundos. La derecha arranca con el cristal. En el pie de cualquier escena aparece una **A** negra sobre fondo blanco mientras Caps Lock está activo y un **LED** mientras la iluminación RGB de esa mitad está encendida.

### Previsualización

Zephyr ejecuta en `native_posix_64` los mismos widgets LVGL que el firmware y captura las filas que recibe el panel simulado de **160 × 68 píxeles, a 1 bit por píxel**. La batería, la conexión, la capa y las muestras de WPM son datos de ejemplo reproducibles. Cada celda amplía una captura 2× sin interpolación.

#### Mitad izquierda

![Vistas de la pantalla izquierda](./docs/display-previews/left-views.png)

#### Mitad derecha

![Escenas de la pantalla derecha](./docs/display-previews/right-scenes.png)

El workflow **Render display previews** compila el simulador, comprueba que dos ejecuciones producen las mismas galerías y actualiza los PNG. Para reproducirlo en Linux con GCC, CMake, Ninja, gperf y device-tree-compiler, ejecuta desde la raíz del repo en un entorno virtual Python 3.12:

```shell
repo="$PWD"
python -m pip install west PyYAML Pillow==13.0.0
mkdir -p build/preview-workspace
cd build/preview-workspace
# Solo la primera vez, en un directorio vacío
python "$repo/scripts/display_sim/setup_workspace.py"
ZEPHYR_TOOLCHAIN_VARIANT=host west build -b native_posix_64 -s "$repo/scripts/display_sim" -d "$repo/build/preview"
cd "$repo"
python scripts/render_display_previews.py
```

## Mejoras futuras

Funcionalidades previstas y propuestas para explorar en este teclado:

- **Batería:** incorporar una curva de descarga LiPo para estimar el porcentaje de carga con más precisión.
- **Efectos RGB:** incorporar los efectos del repositorio de referencia que falten, salvo Heatmap, respetando los controles RGB actuales.
- **Heatmap:** explorar la viabilidad de iluminar cada tecla al pulsarla y apagarla progresivamente, según las posibilidades del hardware.
- **Indicaciones RGB por capa:** explorar la viabilidad de destacar con colores la capa activa y sus funciones, superponiéndolos al efecto RGB.

## Compilación
Para compilar el firmware, abre **Actions → Build ZMK firmware → Run workflow**, selecciona la rama `main` y pulsa **Run workflow** para iniciar la compilación. Cuando termine correctamente, abre esa ejecución y descarga el artefacto con los archivos `.uf2` desde **Artifacts**.


## Flasheo
Conecta una mitad mediante USB.
Usa el atajo `&bootloader` de esa mitad o pulsa dos veces el botón físico de reinicio del nice!nano. La mitad conectada aparecerá como una unidad USB.
Arrastra el archivo .uf2 correspondiente a la unidad.
Orden de programación para el emparejamiento: primero la mitad derecha y, a continuación, la mitad izquierda.

## Reestablecer la configuración
Carga el archivo settings_reset.uf2 para borrar los emparejamientos de Bluetooth y la configuración almacenada en ambas mitades. A continuación, vuelve a flashear el firmware normalmente.
