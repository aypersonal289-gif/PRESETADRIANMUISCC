# PRESET ADRIANMUISC - Manual de instalación

## Opción A: compilar en la nube (sin instalar Visual Studio)
1. Crea una cuenta en github.com y un repositorio nuevo.
2. Sube TODO el contenido de esta carpeta, incluida la carpeta oculta `.github`
   (lo más fácil: GitHub Desktop).
3. Pestaña **Actions** > "Compilar VST3 Windows". Espera a que salga en verde.
4. Abre esa ejecución y descarga **PRESET-ADRIANMUISC-Windows**.
5. Ejecuta `PRESET_ADRIANMUISC_Instalador.exe` (dentro de Installer/Output).
   Windows puede avisar de "editor desconocido" porque no está firmado.

## Opción B: compilar en tu PC
Instala Visual Studio 2022 ("Desarrollo para el escritorio con C++"), CMake y Git.
Haz doble clic en `compilar_windows.bat` y copia `PRESET ADRIANMUISC.vst3` a
`C:\Program Files\Common Files\VST3\`.

## FL Studio
Options > Manage plugins > Find installed plugins. Añádelo como efecto en el canal de la voz.

## Uso
- Botón `...` de cada módulo: ajustes avanzados (tonalidad, Q, knee, tipo, tempo sync, etc.).
- EQ: arrastra los puntos; rueda del ratón = Q. Doble clic en una perilla = valor inicial.
- Botón inferior izquierdo: 10 presets de fábrica, tus presets y eliminar.
- Para modificar un preset: cárgalo, cambia y guarda con el mismo nombre.
- Tus presets se guardan en Documentos\PRESET ADRIANMUISC\Presets.

## Limitaciones de la versión 1.0
- El afinador es para una sola voz; en cambios grandes puede sonar artificial. Elige bien la tonalidad.
  No conserva formantes. Añade unos milisegundos de retardo que no se compensan.
- La reverb es algorítmica; los 4 tipos son variaciones de un mismo motor y el Decay es aproximado.

## Licencia
JUCE se usa bajo AGPLv3 o licencia comercial: revísala (juce.com) antes de vender el plugin.
