[English](INSTALL.md)

# Instalar GabagoolOS en el HiBy R1

Lo más fácil es hacerlo por Wi-Fi, desde la [página de
instalación](https://smallgapsstudio.com/gabagoolos/install/) (en inglés) en tu
móvil u ordenador. No hace falta cable. Los pasos están abajo, y la página
muestra una imagen de cada uno. La misma página también puede instalar con el
cable, con Chrome o Edge en un ordenador.

Funciona en los R1 con el firmware 1.6, 2.0 y 2.1 de HiBy.

## Antes de empezar

1. Carga el R1 al menos al 50 %.
2. Haz una copia de seguridad de tu tarjeta SD.
3. Descarga el firmware oficial del R1 desde el centro de ayuda de HiBy
   (https://store.hiby.com/apps/help-center) y guárdalo en un lugar seguro. Es
   tu camino de vuelta al firmware original.

## Por Wi-Fi

El R1 debe tener una tarjeta microSD con 500 MB libres. Si está conectado a un
ordenador, desconéctalo antes.

1. En el reproductor de HiBy, abre **Wireless** y activa **Wi-Fi**. Conéctate a
   la misma red Wi-Fi que tu móvil u ordenador.
2. En los ajustes del reproductor de HiBy, abre **Import Music via Wi-Fi**. El
   R1 muestra su dirección. Deja esa pantalla abierta.
3. En la [página de
   instalación](https://smallgapsstudio.com/gabagoolos/install/), escribe esa
   dirección y pulsa **Install**. La página envía un solo archivo, `r1.upt`, a
   la tarjeta.
4. De vuelta en el R1, abre **System > Firmware update > Via SD-card** y toca
   **OK**. La fila de encima de Firmware update restablece el reproductor de
   HiBy, así que fíjate bien en cuál tocas.
5. No lo toques hasta que termine. El R1 se reinicia, descomprime GabagoolOS y
   lo arranca.

Esto es para la primera instalación. Nunca sobrescribe un GabagoolOS que
arranca. Si ya lo tienes, mira "Actualizar más adelante".

## A mano, con un solo archivo

Es el mismo archivo que envía la página de instalación. Necesitas un ordenador y
500 MB libres en la tarjeta.

1. Descarga `r1.upt` de la [última
   versión](https://github.com/SmallGaps/gabagoolOS/releases/latest) y no le
   cambies el nombre.
2. Quita de la raíz de la tarjeta cualquier otro archivo `.upt`. Después copia
   `r1.upt` a la raíz, no dentro de una carpeta.
3. Expulsa la tarjeta, desconecta el cable y enciende el R1.
4. En el reproductor de HiBy: **System > Firmware update > Via SD card**.
   Confirma y no lo toques hasta que arranque GabagoolOS.
5. Si después `r1.upt` sigue en la tarjeta, bórralo.

## A mano, con el zip

Para una tarjeta que ya tiene GabagoolOS, o si quieres ver qué se copia en tu
tarjeta.

Unos diez minutos. Necesitas el R1, su cable USB, un ordenador y los dos archivos
de la [última versión](https://github.com/SmallGaps/gabagoolOS/releases/latest):

- `GabagoolOS-<version>-HiBy-R1.zip`: el reproductor. Va en tu tarjeta SD.
- `GabagoolOS-<version>-boot-menu.upt`: el menú de arranque. Lo instalas una sola
  vez con el actualizador de HiBy.

### 1. Pon GabagoolOS en la tarjeta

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

### 2. Instala el menú de arranque (una sola vez)

1. Quita de la raíz de la tarjeta cualquier otro archivo `.upt`.
2. Copia `GabagoolOS-<version>-boot-menu.upt` a la raíz de la tarjeta y cámbiale
   el nombre a **`r1.upt`**. El actualizador de HiBy solo busca ese nombre.
3. Expulsa la tarjeta, desconecta el cable y enciende el R1.
4. En el reproductor de HiBy: **System > Firmware update > Via SD card**
   (Sistema > Actualización de firmware > Desde la tarjeta SD). Confirma y no lo
   toques hasta que se reinicie.
5. Después, borra `r1.upt` de la tarjeta.

Listo. Ahora el R1 arranca en GabagoolOS. Para arrancar el reproductor de HiBy,
ve en GabagoolOS a **Ajustes > Sistema > Avanzado > Menú de inicio** y toca
**Reiniciar en arranque dual**.

Lo instales como lo instales, el menú de arranque es el propio firmware 2.1 de
HiBy con un pequeño menú añadido. Si tu R1 tenía la 1.6 o la 2.0, su reproductor
de HiBy también pasa a la 2.1. Es lo esperado.

## Actualizar más adelante

Conéctate al Wi-Fi y ve a **Ajustes > Sistema > Actualización de software >
Buscar actualizaciones**. En la 1.6.5 y anteriores está en **Ajustes >
Actualización de software**. El reproductor descarga la actualización, la
comprueba y te pide reiniciar. Tus ajustes, tu música, tus listas y tus partidas
guardadas no se tocan nunca. **Versión anterior**, en la misma pantalla, te
devuelve a la versión de antes.

## Si vienes de otro firmware personalizado

- Por Wi-Fi o con el archivo único no tienes que preparar nada. Si la tarjeta
  tiene una carpeta `.rockbox` de Rockbox tal cual o de un firmware basado en
  él, pasa a llamarse `.rockbox-old-1` y se queda en la tarjeta.
- Con el zip, cámbiale tú el nombre antes, por ejemplo a `.rockbox-old`, para
  que no se mezclen.
- Los firmwares que guardan sus archivos en sus propias carpetas pueden quedarse
  como están. Al instalar nuestro menú de arranque se sustituye el del otro
  firmware.

Más adelante puedes borrar las carpetas antiguas si quieres recuperar el espacio.

## Volver al firmware original

1. Copia el archivo del firmware oficial de HiBy a la raíz de la tarjeta con el
   nombre `r1.upt` (antes quita cualquier otro `.upt`).
2. En GabagoolOS, ve a **Ajustes > Sistema > Avanzado > Menú de inicio** y toca
   **Reiniciar en arranque dual**. Elige **HiBy Player** y luego **System >
   Firmware update > Via SD card**.
3. Así se quita el menú de arranque. Borra la carpeta `.rockbox` si quieres
   recuperar el espacio. Tu música no se toca nunca.

## Si tu R1 no arranca

Puede pasar si la batería o la tarjeta fallaron mientras se instalaba el menú de
arranque. El instalador escribe en la memoria del propio R1, no en la tarjeta,
así que tu música debería estar bien.

**Primero, dale tiempo.** Una instalación parece un arranque lento y suele
tardar alrededor de un minuto. Deja el R1 cargando 20 minutos con la tarjeta
puesta y no pulses nada. Luego enciéndelo como siempre y espera 5 minutos.

**¿Sigue sin arrancar?** Mantén pulsado el botón de encendido 15 segundos para
apagarlo. Mantén pulsado Subir volumen, pulsa el botón de encendido y no sueltes
Subir volumen durante 10 segundos. Espera 5 minutos. Si el archivo del menú de
arranque sigue en la tarjeta, esto lo instala otra vez.

**Si eso no ayuda,** pon un archivo nuevo en la tarjeta. Mientras el R1 no
arranque, el ordenador no puede ver la tarjeta a través de él, así que necesitas
un lector de tarjetas, o un ordenador o móvil con ranura para la tarjeta.

1. Descarga `GabagoolOS-<version>-boot-menu.upt` de la [última
   versión](https://github.com/SmallGaps/gabagoolOS/releases/latest). No
   descargues el zip ni el archivo `.gbupdate`.
2. Mantén pulsado el botón de encendido 15 segundos para apagar el R1. Saca la
   tarjeta y ponla en el lector.
3. Copia el archivo a la raíz de la tarjeta, no dentro de una carpeta, y
   cámbiale el nombre a `r1.upt`. Si ya hay un `r1.upt`, reemplázalo. Si hay un
   `update.upt`, muévelo a una carpeta.
4. Expulsa la tarjeta y vuelve a ponerla en el R1.
5. Mantén pulsado Subir volumen, pulsa el botón de encendido y no sueltes Subir
   volumen durante 10 segundos.
6. No lo toques durante 5 minutos. El R1 instala el archivo y arranca solo.
7. Cuando vuelva a funcionar, borra `r1.upt` de la raíz de la tarjeta.

**¿Todavía no arranca?** Repite los pasos 2 a 6 con el firmware oficial de HiBy.
En el [centro de ayuda de HiBy](https://store.hiby.com/apps/help-center), abre
"HiBy R1 Firmware Download & Guidance". Elige **V2.1**, no una versión anterior.
Así vuelve el reproductor de HiBy y se quita nuestro menú de arranque.
GabagoolOS y tu música se quedan en la tarjeta. Cuando se abra el reproductor de
HiBy, deja el R1 encendido un minuto antes de apagarlo.

El botón Bajar volumen no sirve aquí. Ese botón abre nuestro menú de arranque,
que es justo la parte que falta.

Hemos probado a instalar así el archivo del menú de arranque, pero solo en un R1
que todavía funcionaba, anterior al firmware 2.0 de HiBy. No lo hemos probado en
uno que no arranca, ni hemos probado los archivos V2.0 y V2.1 de HiBy.

¿Sigue sin funcionar? Escribe a hello@smallgapsstudio.com y dinos qué muestra la
pantalla.

## Si algo sale mal

- **«GabagoolOS isn't on this card»** (GabagoolOS no está en esta tarjeta): el
  R1 no encuentra `.rockbox` en la raíz de la tarjeta. Cópiala ahí (paso 1, con
  los archivos ocultos visibles).
- **«GabagoolOS couldn't start»** (GabagoolOS no pudo arrancar): los archivos
  están, pero dañados, muchas veces por una copia que no terminó. Copia otra vez
  `.rockbox` desde el zip y combina las carpetas, como al actualizar
  (paso 1). En un Mac, no elijas **Reemplazar**: borra tus ajustes y tus partidas
  guardadas. ¿No aparece **Combinar**, o sigue sin arrancar? Cambia el nombre de
  la `.rockbox` de la tarjeta a `rockbox-old` y copia después la nueva.
  GabagoolOS arranca como recién instalado, y tus ajustes y partidas de antes se
  quedan en `rockbox-old`.
- **Se queda en la imagen de inicio**: puede que un archivo de la tarjeta esté
  dañado. Mantén pulsado el botón de encendido hasta que se apague la pantalla,
  saca la tarjeta y ponla en un lector de tarjetas en el ordenador. Abre la
  [página de instalación](https://smallgapsstudio.com/gabagoolos/install/) en
  Chrome o Edge, elige la tarjeta y pulsa el botón. La página comprueba cada
  archivo y cambia los dañados. Tus ajustes, temas, historial y listas se
  quedan.
- **«Cannot boot Rockbox!»**: lo mismo que el primero, en un menú de arranque más
  antiguo.
- Pulsa cualquier botón en esas pantallas para ir al menú de arranque. HiBy
  Player también está en ese menú.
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
