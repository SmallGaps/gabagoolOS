[English](INSTALL.md)

# Instalar GabagoolOS en el HiBy R1

Unos diez minutos. Necesitas el R1, su cable USB, un ordenador y los dos archivos
de la [última versión](https://github.com/SmallGaps/gabagoolOS/releases/latest):

- `GabagoolOS-<version>-HiBy-R1.zip`: el reproductor. Va en tu tarjeta SD.
- `GabagoolOS-<version>-boot-menu.upt`: el menú de arranque. Lo instalas una sola
  vez con el actualizador de HiBy.

Funciona en los R1 con el firmware 1.6 y 2.0 de HiBy, incluidas las unidades más
nuevas que ya vienen con la 2.0.

## Antes de empezar

1. Carga el R1 al menos al 50 %.
2. Haz una copia de seguridad de tu tarjeta SD.
3. Descarga el firmware oficial del R1 desde el centro de ayuda de HiBy
   (https://store.hiby.com/apps/help-center) y guárdalo en un lugar seguro. Es
   tu camino de vuelta al firmware original.

## 1. Pon GabagoolOS en la tarjeta

El zip contiene una carpeta llamada `.rockbox`. Su nombre empieza por un punto,
así que tu ordenador la oculta. Es el paso que más gente se salta.

1. Descomprime el zip. Verás `START HERE.txt` y, cuando se muestren los archivos
   ocultos, la carpeta `.rockbox`.
2. Muestra los archivos ocultos:
   - **Mac:** en el Finder, pulsa Cmd + Mayúsculas + . (la tecla del punto).
   - **Windows 11:** Explorador de archivos > Vista > Mostrar > Elementos ocultos.
   - **Windows 10:** Explorador de archivos > Vista > marca Elementos ocultos.
   - **Linux y Chromebook:** pulsa Ctrl + H en la app Archivos.
3. Copia `.rockbox` a la **raíz de la tarjeta**, no dentro de otra carpeta.
   - **¿Actualizas en lugar de instalar por primera vez?** Combina, no
     reemplaces, para conservar tus ajustes y tus partidas guardadas. En un Mac,
     mantén pulsada la tecla **Opción** mientras arrastras `.rockbox` a la
     tarjeta y elige **Combinar**. En Windows, elige **Reemplazar los archivos en
     el destino** (Windows combina las carpetas).
4. Expulsa la tarjeta en el ordenador antes de desconectar el cable.

Si `.rockbox` acabó una carpeta más adentro de la cuenta, los menús de arranque
recientes la encuentran y la mueven solos a la raíz de la tarjeta. No se borra
nada.

## 2. Instala el menú de arranque (una sola vez)

1. Quita de la raíz de la tarjeta cualquier otro archivo `.upt`.
2. Copia `GabagoolOS-<version>-boot-menu.upt` a la raíz de la tarjeta y cámbiale
   el nombre a **`r1.upt`**. El actualizador de HiBy solo busca ese nombre.
3. Expulsa la tarjeta, desconecta el cable y enciende el R1.
4. En el reproductor de HiBy: **System > Firmware update > Via SD card**
   (Sistema > Actualización de firmware > Desde la tarjeta SD). Confirma y no lo
   toques hasta que se reinicie.
5. Después, borra `r1.upt` de la tarjeta.

El menú de arranque es el propio firmware 2.0 de HiBy con un pequeño menú
añadido. Si tu R1 tenía la 1.6, su reproductor de HiBy también pasa a la 2.0. Es
lo esperado.

Listo. Ahora el R1 arranca en GabagoolOS. Para arrancar el reproductor de HiBy,
**mantén pulsado Bajar volumen mientras lo enciendes**.

## Actualizar más adelante

Conéctate al Wi-Fi y ve a **Ajustes > Actualización de software > Buscar
actualizaciones**. El reproductor descarga la actualización, la comprueba y te
pide reiniciar. Tus ajustes, tu música, tus listas y tus partidas guardadas no se
tocan nunca. **Versión anterior**, en la misma pantalla, te devuelve a la versión
de antes.

## Si vienes de otro firmware personalizado

1. Si la tarjeta ya tiene una carpeta `.rockbox` de ese firmware (la usan
   Rockbox tal cual y los firmwares basados en él), cámbiale antes el nombre,
   por ejemplo a `.rockbox-old`, para que no se mezclen. Los firmwares que
   guardan sus archivos en sus propias carpetas pueden quedarse como están.
2. Después sigue los pasos 1 y 2 de arriba. Al instalar nuestro menú de arranque
   se sustituye el del otro firmware.

Más adelante puedes borrar las carpetas antiguas si quieres recuperar el espacio.

## Volver al firmware original

1. Copia el archivo del firmware oficial de HiBy a la raíz de la tarjeta con el
   nombre `r1.upt` (antes quita cualquier otro `.upt`).
2. Mantén pulsado Bajar volumen mientras enciendes el R1, elige **HiBy Player** y
   luego **System > Firmware update > Via SD card**.
3. Así se quita el menú de arranque. Borra la carpeta `.rockbox` si quieres
   recuperar el espacio. Tu música no se toca nunca.

## Si algo sale mal

- **«GabagoolOS isn't on this card»** (GabagoolOS no está en esta tarjeta): el
  R1 no encuentra `.rockbox` en la raíz de la tarjeta. Cópiala ahí (paso 1, con
  los archivos ocultos visibles).
- **«GabagoolOS couldn't start»** (GabagoolOS no pudo arrancar): los archivos
  están, pero dañados, muchas veces por una copia que no terminó. Copia una
  `.rockbox` nueva desde el zip, reemplazando la antigua, y vuelve a encender el
  R1.
- **«Cannot boot Rockbox!»**: lo mismo que el primero, en un menú de arranque más
  antiguo.
- Pulsa cualquier botón en esas pantallas para ir al menú de arranque. Desde ahí,
  HiBy Player siempre funciona.
- **Cualquier otra cosa:** en GabagoolOS, **Ajustes > Sistema > Informes de
  errores > Crear un informe de error**, y luego envíanos el archivo
  `gabagool-report-….txt`, que está en la raíz de la tarjeta, en un
  [issue de GitHub](https://github.com/SmallGaps/gabagoolOS/issues) o en
  [r/GabagoolOS](https://www.reddit.com/r/GabagoolOS/).

## Cuida tu tarjeta (Look after your card)

- Expulsa siempre la tarjeta en el ordenador antes de desconectar el cable.
- Apaga el R1 desde GabagoolOS (mantén pulsado el botón de encendido y apágalo)
  en vez de dejar que se agote la batería.
- Si GabagoolOS dice **«Tu tarjeta SD necesita una revisión rápida»**, ejecuta
  Primera ayuda en Utilidad de Discos (Mac) o Propiedades > Herramientas >
  Comprobar (Windows) y vuelve a poner la tarjeta.

GabagoolOS es un proyecto de fans; HiBy no lo ha creado ni le da soporte.
Instalar un firmware es bajo tu propia responsabilidad; ten a mano el archivo
oficial de HiBy.
