# Mediateca

Aplicación de escritorio para gestionar y calcular el precio de copias de
paquetes de vídeos (series) a dispositivos extraíbles.

## Características

- Escaneo de carpetas raíz configurables para detectar series (carpetas que
  contienen vídeos directamente).
- Buscador por nombre con filtrado parcial.
- Panel de información de cada serie: portada, sinopsis, tamaño y precio.
- Selección de archivos individuales dentro de una serie.
- Cola de copia con detección de duplicados y exclusión de archivos.
- Cálculo del precio según una tabla de precios configurable, con
  redondeo hacia arriba y descomposición voraz.
- Detección de dispositivos extraíbles y comprobación de espacio libre.
- Copia real de archivos preservando la estructura de carpetas.
- Ajustes generales: resolución de ventana, maximizado e idioma.
- Traducciones mediante gettext (español incluido).

## Requisitos

- C++20
- gtkmm-3.0, glibmm-2.4, giomm-2.4
- CMake >= 3.16
- nlohmann/json (incluido en third_party/nlohmann/json.hpp)
- gettext (msgfmt) para las traducciones

### Linux (Debian/Ubuntu)

``` bash
sudo apt install build-essential cmake pkg-config libgtkmm-3.0-dev gettext
```

### Windows (MSYS2 / MinGW-w64)

``` batch
pacman -S mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake \
          mingw-w64-x86_64-pkg-config mingw-w64-x86_64-gtkmm3 gettext
```

## Compilación

``` bash
mkdir build && cd build
cmake -DCMAKE_INSTALL_PREFIX=/usr ..
make -j2
```

## Instalación

``` bash
make install DESTDIR=$(FAKEROOT)

El prefijo de instalación se controla con la variable estándar de CMake
CMAKE_INSTALL_PREFIX. Por defecto es /usr/local.
```

## Estructura del proyecto

include/        Cabeceras
src/            Implementación
assets/         Iconos y archivos de escritorio
po/             Traducciones (gettext)
third_party/    Dependencias embebidas (nlohmann/json)

## Uso

1. Abre la aplicación. Se lanza un escaneo inicial de las raíces
   configuradas.
2. En ajustes, añade las carpetas raíz donde están tus series y define la
   tabla de precios.
3. Busca una serie en el panel izquierdo y selecciónala para ver su
   información en el panel central.
4. Pulsa "Seleccionar archivos" para elegir los vídeos que quieres copiar.
5. Elige el dispositivo de destino en el panel derecho y pulsa "Comenzar
   copia".
6. Al terminar, la aplicación vuelve al estado inicial y la cola se limpia.

## Configuración

El archivo de configuración se guarda en:

- Linux: ~/.config/mediateca/config.json
- Windows: %APPDATA%/mediateca/config.json

Contiene las raíces, la moneda, la tabla de precios, el tamaño de ventana y
el idioma.

## Idiomas

La aplicación usa gettext. Los archivos .po están en po/ y se compilan a
.mo durante la compilación. El idioma se puede seleccionar en ajustes
(sistema, inglés o español).

## Licencia

Este proyecto se distribuye bajo la licencia GNU General Public License
v3.0 o posterior (GPLv3-or-later).

Puedes consultar el texto completo de la licencia en:
https://www.gnu.org/licenses/gpl-3.0.html