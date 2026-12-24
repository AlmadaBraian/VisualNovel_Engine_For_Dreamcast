# Compatibilidad AICA para VisualNovel_v6

## Estado

Solucion provisional, reproducible y reversible.
Validada funcionalmente en Flycast 2.5 el 24/12/2026.
Pendiente de validacion en hardware Dreamcast real.

## Problema

Tras actualizar KallistiOS, VisualNovel_v6 dejo de
reproducir audio en Flycast 2.5.

El problema tambien se reprodujo utilizando el ejemplo
oficial de efectos de sonido de KallistiOS.

Las pruebas permitieron aislar el problema mediante
la sustitucion del firmware ARM de AICA, manteniendo
la interfaz SH4 de la revision actual de KallistiOS.

## Procedencia

Repositorio original:
https://github.com/KallistiOS/KallistiOS

Revision de KallistiOS utilizada:
06c34108e124cef903dc05419463dbcc386196e9

Version: KallistiOS 2.3.0

Revision de procedencia del firmware original:
6e42550a3e06a960e16e248ea48eae53fe20e5cb

## Archivos

- snd_iface.c:
  Interfaz SH4 de la revision actual de KallistiOS.

- firmware_original.drv:
  Firmware ARM historico extraido de stream.drv.prebuilt.

- snd_stream_drv.c:
  Archivo generado automaticamente mediante bin2c.

- snd_iface_legacy.o:
  Objeto generado automaticamente mediante kos-cc.

- LICENSE.KOS:
  Licencia de KallistiOS de la revision actual.

- LICENSE.FIRMWARE.KOS:
  Licencia correspondiente a la revision historica.

Los archivos generados no deben incorporarse a Git.

## Integridad del firmware

Tamano: 3272 bytes (0xCC8).

SHA-256:
e7361fb5c616f2358c4ca9c180d80f1eeac4dae6592e319b1a7bc7b691b62422

## Resultados experimentales

Pruebas realizadas con el ejemplo oficial SFX de KOS:

| Firmware | Bytes | Audio en Flycast 2.5 |
| --- | ---: | --- |
| Original | 3272 | Funciona |
| Anterior al cambio de escritura de 8 bits | 3344 | No funciona |
| Actual | 3360 | No funciona |

Principal cambio sospechoso:

8690c6dd - aica: Enhanced driver initialization.

No se ha determinado la causa raiz exacta.
No se atribuye definitivamente el problema a KallistiOS
ni a Flycast.

## Compilacion

Firmware original, habilitado por defecto:

    make

Seleccion explicita del firmware original:

    make AICA_LEGACY=1

Utilizar el firmware nativo de KallistiOS:

    make AICA_LEGACY=0

Compilar solamente la capa de compatibilidad:

    make compat/aica/snd_iface_legacy.o

El Makefile genera automaticamente el firmware embebido
y compila el objeto de compatibilidad.

El ELF se reenlaza para evitar reutilizar una variante
de firmware diferente de la seleccionada.

No se modifica la instalacion de KallistiOS.

## Autoria y licencia

Codigo procedente de KallistiOS.

Interfaz SH4:
- Copyright (C) 2000-2002 Megan Potter.
- Copyright (C) 2024 Ruslan Rostovtsev.

Autores identificados en el firmware ARM:
- Copyright (C) 2000-2002 Megan Potter.
- Copyright (C) 2024 Stefanos Kornilios Mitsis Poiitidis.

Se conservan los avisos originales de autoria y los
textos de licencia correspondientes.

Consultar LICENSE.KOS y LICENSE.FIRMWARE.KOS.

## Limitaciones

- Pendiente de validacion en Dreamcast real.
- Causa raiz de la regresion sin determinar.
- Compatibilidad con futuras revisiones de KOS no garantizada.
- No se ha reconstruido el firmware ARM desde sus fuentes:
  se conserva el binario historico publicado por KallistiOS.
- No constituye una solucion general para todos los
  problemas de audio de Dreamcast o Flycast.

## Retirada futura

Cuando se disponga de una solucion definitiva,
debera validarse el firmware nativo de KallistiOS
antes de retirar esta capa de compatibilidad.
