<div align="center">

# Country-Box

**Ports nativos para Linux, Steam Deck y Windows de *Donkey Kong Country Returns HD* y *Donkey Kong Country: Tropical Freeze*,
compilados en tu computadora a partir de tu propia copia.**

[English](../README.md) · [Guía de instalación](INSTALL.md) · [Instalar con un agente de IA](../AGENT-INSTALL.md) ·
[Problemas conocidos](KNOWN-ISSUES.md) · [Sobre el proyecto](ABOUT.es.md) · [Cambios](../CHANGELOG.md)


![El launcher de Country-Box](images/launcher.webp)

*El launcher: su arte es propio, dibujado en código. Por respeto a los dueños de los juegos, este repositorio no
muestra capturas ni video de los juegos.*

</div>

Quería jugar estos dos juegos de forma nativa en mi Steam Deck, fáciles de instalar y fluidos al jugar, y no encontré
ninguna recompilación de ninguno. Así que hice una. El código del juego se convierte a C y se compila como un programa
nativo para Linux o Windows en tu propia computadora.

> **Country-Box no incluye nada de los juegos.** Tú pones tu propia copia; el launcher la verifica, compila el juego y
> lo ejecuta. Nada aquí extrae ni descifra nada, y este proyecto nunca dice dónde conseguir un juego.

## Requisitos

**Tu propia copia del juego**: Nintendo Switch, extraída en una carpeta con `exefs/` y `romfs/`:

| Juego | Versión | Región probada | Title ID |
|---|---|---|---|
| Donkey Kong Country Returns HD | 1.0.0; 1.1.0 | EE. UU. | `01009D901BC56000` |
| Donkey Kong Country: Tropical Freeze | 1.0.0; 1.0.2 | EE. UU. | `0100C1F0051B6000` |

En Switch, las otras regiones suelen traer los mismos archivos; el launcher revisa tu copia y te dice si coincide.

**Una computadora para compilarlo:**

- **x86-64** con un CPU que tenga AVX2 (Intel Haswell / AMD Zen o más nuevo) y una GPU con Vulkan, con **Linux** o
  **Windows**.
- **Linux:** el AppImage trae un kit de compilación para PCs sin compilador. Si aún falta algo, el launcher te da el
  comando exacto para tu distribución.
- **Windows** (🧪 experimental: probado bajo Wine y por algunos jugadores en Windows): no hay que instalar nada; el
  compilador (llvm-mingw), Python y las librerías vienen en el ZIP.
- **Steam Deck:** puedes preparar el juego en la propia Deck, o compilarlo en una PC con Linux y usar **Import a build**.

En Windows, los videos H.264 usan el binario OpenH264 de Cisco. El ZIP no lo incluye: el primer Prepare descarga
`openh264-2.6.0-win64.dll.bz2` desde `ciscobinary.openh264.org`, verifica el SHA-256 de la DLL
(`2076cb5675ec6c1a4c70e7a2a322552f547b6eeed649d6dfcd9e02a543b24691`) y la guarda en `Country-Box-data/openh264/`.
Si la descarga falla, pulsa Prepare de nuevo o baja el archivo a esa carpeta. Puedes desactivar y activar el códec en
la pestaña About (los juegos lo necesitan para arrancar).

OpenH264 Video Codec provided by Cisco Systems, Inc. [Licencia](../core/tools/openh264-BINARY_LICENSE.txt).

## Instalar

**Linux y Steam Deck**

1. Baja el AppImage desde [Releases](https://github.com/zWalt01/Country-Box/releases) y dale permiso de ejecución.
   También hay un `.tar.gz` si prefieres no usar AppImages.
2. Ábrelo, elige **Add your copy** y señala la carpeta de tu juego.
3. Pulsa **PREPARE**: la primera vez, unos 9 minutos para *Returns HD* y 2½ para *Tropical Freeze* en una PC de 8
   núcleos.
4. Pulsa **PLAY**.

**Windows** (🧪 experimental)

1. Baja el ZIP de Windows desde [Releases](https://github.com/zWalt01/Country-Box/releases) y extráelo donde quieras.
2. Ejecuta `country-box-launcher.exe` y sigue los mismos pasos: **Add your copy**, **PREPARE**, **PLAY**. Para actualizar Country-Box, extrae el ZIP
   nuevo encima de la carpeta.

¿Usas un agente de IA? Dale [AGENT-INSTALL.md](../AGENT-INSTALL.md). Todos los detalles: [INSTALL.md](INSTALL.md).

## Funciones

**Experimental**

- **Estados de guardado:** F5 guarda, F6 carga; se conservan los 3 últimos mientras el juego siga abierto.
- **Cooperativo local para dos** en ambos juegos: `MP4_COOP=1` (el jugador 2 aún no tiene vibración ni giroscopio).
- **120 Hz nativos en *Tropical Freeze* 1.0.0:** `CB_DKCTF_120=1`, con una pantalla de 120 Hz.
- **Mods de RomFS** con `MP4_ROMFS_MODS`.

**Línea de comandos**

`--returns` o `--freeze` abre un juego sin pasar por el launcher, útil para Steam o un acceso directo
([cómo](INSTALL.md#start-a-game-directly-steam-shortcuts), en inglés). `--help` muestra `--skip`, `--fullscreen`,
`--windowed`, `--resolution WxH`, `--data-dir DIR` y más.

En las opciones de inicio de Steam, las variables se escriben así: `MP4_COOP=1 %command%`.

## Estado — versión 1.0.12

| | Returns HD | Tropical Freeze |
|---|---|---|
| Jugable | ✅ juego completo, PC y Steam Deck | ✅ PC y Steam Deck |
| Fluidez | 60 fps en los 81 niveles; 99.9 % de los frames sin tirones | 60 fps en los niveles medidos |
| Steam Deck | 60 fps con la APU a 8–9 W | se juega bien |
| Shaders | 1.0.0: preparados antes de jugar; 1.1.0: se traducen al aparecer por primera vez (tirones cortos) | algunos se compilan al cargar un nivel: pausas cortas ([problema conocido](KNOWN-ISSUES.md)) |
| Pantalla 16:10 | 16:9 | ✅ 16:10 nativo |
| Estados de guardado | 🧪 experimental ([se busca opinión](KNOWN-ISSUES.md), en inglés) | 🧪 experimental |

Cómo se midió cada cifra: [TESTING.md](TESTING.md) (en inglés).

## Sobre el proyecto

Soy Walter, estudiante de ciencia de datos, y quería saber qué tan difícil es de verdad un proyecto así. Lo construí
dirigiendo agentes de IA y comprobando cada resultado con corridas reales; la historia está en
[ABOUT.es.md](ABOUT.es.md). Dudas y errores: [Issues](https://github.com/zWalt01/Country-Box/issues).

Basado en el núcleo de recompilación de [Metroid Prime 4 Recomp](https://github.com/jaigner-hub/metroid-prime-4-recomp)
de Jeff Aigner y los proyectos detrás de él; créditos completos en [CREDITS.md](CREDITS.md).

## Licencia y aviso legal

MIT — ver [LICENSE](../LICENSE). *Donkey Kong Country Returns HD* y *Tropical Freeze* pertenecen a Nintendo, Retro
Studios y Forever Entertainment; Country-Box es un proyecto independiente y sin fines de lucro, sin relación con ellos.
Necesitas tu propia copia obtenida legalmente. Declaración completa: [LEGAL.es.md](LEGAL.es.md).
