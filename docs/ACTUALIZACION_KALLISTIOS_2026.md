# Actualizacion de KallistiOS - Diciembre de 2026

Proyecto: Enlace Nocturno / VisualNovel_v6
Fecha: 24/12/2026
Estado: Actualizacion funcional validada en Flycast 2.5.

## 1. Objetivos

- Actualizar el entorno de desarrollo Dreamcast.
- Recuperar la compilacion de VisualNovel_v6.
- Mantener el funcionamiento de la novela visual.
- Investigar preliminarmente SH4ZAM.
- Preparar el entorno para el futuro motor 3D.

Durante la investigacion se decidio priorizar la
recuperacion de la novela visual y postergar el
desarrollo del nuevo motor 3D.

## 2. Entorno de desarrollo

Entorno Windows con DreamSDK.

KallistiOS anterior:
6e42550a3e06a960e16e248ea48eae53fe20e5cb

KallistiOS actualizado:
06c34108e124cef903dc05419463dbcc386196e9

Version actual: KallistiOS 2.3.0.

Compiladores:
- SH4 GCC/G++ 13.2.0.
- ARM GCC 8.5.0.

Configuracion SH4:
-m4-single

Ubicacion de KallistiOS:
/opt/toolchains/dc/kos

Sysroot:
/opt/toolchains/dc/kos/sysroot/dreamcast

No se actualizaron los compiladores durante esta etapa.

## 3. Actualizacion de KallistiOS

La actualizacion inicial mediante DreamSDK presento
problemas relacionados con environ.sh.

La estructura actual de KallistiOS utiliza:

    env/environ_base.sh

En lugar de:

    environ_base.sh

Se corrigio la ruta y se establecio explicitamente
KOS_TOOLCHAIN=gcc.

Posteriormente se reconstruyo KallistiOS.

Se conservaron respaldos de la configuracion anterior.

## 4. Actualizacion de kos-ports

Revision anterior:
57fb1f4b332e1d2af4b8becaa0aa994602b3f72d

Revision utilizada para las nuevas bibliotecas:
ad5e8f7f8f200422679112f0ce338cd73ffcfd96

Se creo un worktree independiente:

/opt/toolchains/dc/kos-ports-next

Esto permitio conservar el repositorio anterior
y trabajar con versiones actualizadas de las bibliotecas.

Bibliotecas instaladas:

| Biblioteca | Version |
| --- | --- |
| zlib | 1.4 |
| libpng | 1.6.59 |
| libkmg | 2.0.0 |
| libwav | 1.0.0 |
| Lua | 5.5.0 |

La instalacion de libimageload no fue completada.
No fue necesaria para recuperar la novela visual.

## 5. Incompatibilidad de bibliotecas anteriores

Las bibliotecas compiladas para la version anterior
de KallistiOS presentaron incompatibilidades de enlazado.

Entre ellas se detectaron referencias a:

    __real_dbglog

La actualizacion de las bibliotecas permitio superar
estos problemas.

Se incorporaron las rutas del sysroot al Makefile.

## 6. Compatibilidad de tipos

La actualizacion de KallistiOS introdujo diferencias
respecto de los tipos utilizados por el codigo historico.

Se incorporo kos_legacy_compat.h para preservar
temporalmente la compatibilidad con dichos tipos.

Esta capa no constituye una modernizacion completa
del codigo fuente.

## 7. Actualizacion de libpng

La nueva version de libpng no proporciona las
funciones historicas utilizadas por el proyecto:

- png_to_img
- png_to_texture
- PNG_FULL_ALPHA

Se adapto el cargador de texturas PNG para utilizar
la API simplificada de libpng.

Proceso:

1. Decodificacion de la imagen en formato RGBA.
2. Calculo de dimensiones de textura compatibles.
3. Conversion de pixeles a ARGB4444.
4. Preparacion del buffer en memoria principal.
5. Reserva de memoria de video.
6. Transferencia mediante pvr_txr_load.
7. Liberacion de los buffers temporales.

La visualizacion de imagenes y transparencias
fue comprobada en Flycast.

Durante la compilacion de libpng fue necesario
adaptar temporalmente el script genout.cmake para
ejecutar kos-cc mediante Bash.

Esta adaptacion pertenece al proceso de instalacion
de la biblioteca y debera revisarse si se reconstruye
el entorno desde cero.

## 8. Inicializacion de PVR

La desactivacion de libKGL elimino indirectamente
la inicializacion de PVR que realizaba glKosInit.

Esto produjo un error al reservar memoria de video.

Se incorporo la inicializacion explicita mediante:

    pvr_init_defaults()

La novela visual utiliza directamente las funciones
de renderizado PVR de KallistiOS.

## 9. Situacion del motor 3D

libKGL fue retirado de las versiones recientes
de kos-ports.

Se identifico GLdc como alternativa disponible
mediante el paquete libGL, version 1.1.1.

Durante esta etapa se desactivo la integracion
del antiguo renderizador 3D para recuperar
la compilacion de la novela visual.

No se selecciono una arquitectura definitiva
para el nuevo motor 3D.

El codigo historico debe conservarse como antecedente.

La futura arquitectura debera evaluarse
independientemente de esta actualizacion.

## 10. Regresion de audio AICA

Tras actualizar KallistiOS se detecto ausencia
de audio en Flycast 2.5.

El problema afectaba tanto a la reproduccion
mediante libwav como a los efectos de sonido.

El audio funcionaba en nullDC.

Tambien se comprobo que una version anterior
del CDI reproducia audio correctamente en Flycast.

Se investigaron:

- Inicializacion de libwav.
- Inicializacion de snd_init.
- Carga de efectos de sonido.
- Volumen maestro de AICA.
- Firmware ARM.
- Cambios recientes de KallistiOS.
- Ejemplo oficial de efectos de sonido.

El ejemplo oficial de KallistiOS tambien presento
ausencia de audio en Flycast.

El ajuste del volumen maestro no resolvio el problema.

## 11. Experimentos con firmware AICA

Se construyeron variantes aisladas del ejemplo SFX,
manteniendo la interfaz SH4 actual y sustituyendo
el firmware ARM incorporado.

| Firmware | Bytes | Audio en Flycast 2.5 |
| --- | ---: | --- |
| Original | 3272 | Funciona |
| Anterior al cambio de escritura de 8 bits | 3344 | No funciona |
| Actual | 3360 | No funciona |

SHA-256 del firmware original:

e7361fb5c616f2358c4ca9c180d80f1eeac4dae6592e319b1a7bc7b691b62422

SHA-256 del firmware intermedio:

928fd5854911f4f0c7908cef9dafaaea4d3c8f68644f79c6f542da5337be80d0

SHA-256 del firmware actual:

d9402138324f32553ba103ed84a84dbc89b40301ed140468ff2624c36fb9beab

El firmware generado por el compilador ARM actual
coincidio con el firmware precompilado de KallistiOS.

Principal cambio sospechoso:

8690c6dd - aica: Enhanced driver initialization.

La causa raiz exacta no fue determinada.

No se atribuye definitivamente el problema
a KallistiOS ni a Flycast.

## 12. Solucion de compatibilidad AICA

Se incorporo una capa local en:

    compat/aica/

Esta capa contiene:

- Interfaz SH4 de la revision actual de KallistiOS.
- Firmware ARM de la revision historica.
- Documentacion tecnica.
- Licencias originales.

El Makefile genera automaticamente el codigo
del firmware embebido mediante bin2c y compila
el objeto de compatibilidad mediante kos-cc.

No requiere modificar la instalacion de KallistiOS.

Configuraciones:

    make AICA_LEGACY=1

Utiliza el firmware original.

    make AICA_LEGACY=0

Utiliza el firmware nativo de KallistiOS.

El firmware original queda habilitado por defecto.

Se fuerza el reenlazado del ELF para evitar
reutilizar un ejecutable de otra configuracion.

La solucion permite recuperar el audio en Flycast.

Consultar compat/aica/README.md para mas detalles.

## 13. Validacion funcional

Se realizo una compilacion desde cero,
incluyendo la regeneracion de la capa AICA.

Se retiraron los diagnosticos temporales de audio.

Se genero un nuevo CDI de validacion.

El usuario confirmo que la prueba funcional
en Flycast 2.5 fue satisfactoria.

No se realizo una validacion en hardware real.

## 14. Limitaciones de nullDC

Durante las pruebas se observo que nullDC
reproducia audio y video, pero no mostraba
correctamente determinadas imagenes y sprites.

Se realizaron pruebas de formatos de textura,
transferencias, profundidad y renderizado.

No se determino la causa exacta.

El usuario indico que el problema de sprites
tambien existia antes de actualizar KallistiOS.

Por lo tanto, no se considera una regresion
confirmada de esta actualizacion.

La investigacion de nullDC queda postergada.

## 15. Investigacion preliminar de SH4ZAM

Se identifico SH4ZAM como una biblioteca candidata
para optimizar operaciones matematicas en SH4.

Posibles areas de evaluacion futura:

- Transformaciones vectoriales.
- Operaciones matriciales.
- Cuaterniones.
- Transformaciones de vertices.
- Animacion esqueletica.
- Preparacion de geometria para PVR.

No se incorporo SH4ZAM al juego.

No se selecciono como dependencia definitiva.

Su evaluacion debera incluir compatibilidad,
precision, rendimiento y pruebas en Dreamcast real.

SH4ZAM no sustituye los algoritmos de geometria
robusta investigados para el editor Windows.

## 16. Respaldos

Respaldo del entorno anterior:

/home/54117/dreamsdk_backups/20261222_222658

Respaldo de la solucion AICA funcional:

/home/54117/dreamsdk_backups/VisualNovel_v6_AICA_20261224_021940

Directorio de experimentos AICA:

/home/54117/aica_experiment

El respaldo de AICA contiene:

- CDI funcional.
- ELF funcional.
- Mapa de enlazado.
- Makefile.
- Variantes de firmware.
- Ejemplos experimentales.
- Codigo de diagnostico.
- Inventario SHA-256.

Se verifico satisfactoriamente la integridad
de los archivos incluidos en dicho inventario.

Los respaldos son locales y no forman parte
del repositorio Git.

## 17. Limpieza del repositorio

Se corrigio la codificacion de .gitignore,
anteriormente almacenado en UTF-16 LE.

Se incorporaron reglas para excluir:

- Objetos compilados.
- Ejecutables generados.
- Imagenes CDI e ISO.
- Mapas de enlazado.
- Romdisk generado.
- Archivos temporales.
- Configuracion local.
- Archivos generados de compatibilidad AICA.

Se retiraron del indice de Git 32 archivos
generados o de configuracion local.

No se eliminaron fisicamente.

Se conservaron los respaldos historicos
y los ejecutables de herramientas auxiliares
pendientes de revision independiente.

## 18. Licencias

Se conservaron los avisos originales de autoria
del codigo incorporado de KallistiOS.

Se incluyeron las licencias correspondientes
a las dos revisiones utilizadas.

Las licencias no son identicas byte a byte.

SHA-256 de LICENSE.KOS:

1e7743bbc5c75c738b102f5d4c4dc80ca09bdbe5d9950702b3d92fed358a9fef

SHA-256 de LICENSE.FIRMWARE.KOS:

2a347a831429e50b3c9712242fa514d568f4072ea2191ff4c554f587f778364f

Las distribuciones binarias deberan incluir
los avisos y licencias correspondientes.

Esta revision no constituye una auditoria completa
de las licencias de todas las dependencias.

## 19. Pendientes

- Validar el juego en Dreamcast real.
- Determinar la causa raiz de la regresion AICA.
- Evaluar futuras actualizaciones de KallistiOS.
- Retirar la compatibilidad AICA cuando exista
  una solucion definitiva validada.
- Investigar los problemas graficos de nullDC.
- Disenar la arquitectura del nuevo motor 3D.
- Evaluar GLdc y renderizado PVR directo.
- Evaluar SH4ZAM mediante experimentos aislados.
- Revisar herramientas auxiliares y sus binarios.
- Documentar la reconstruccion integral del SDK.

## 20. Conclusion

La actualizacion permitio recuperar la compilacion
y el funcionamiento de VisualNovel_v6 en Flycast 2.5.

Se dispone de un entorno actualizado para continuar
el desarrollo de Enlace Nocturno.

La compatibilidad AICA es una solucion provisional,
reproducible y reversible.

La arquitectura del futuro motor 3D permanece abierta.

Esta actualizacion no modifica las decisiones
arquitectonicas del editor Windows de Enlace Nocturno
ni implica el avance de sus etapas de desarrollo.
