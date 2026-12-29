# Compresor de archivos · 10 algoritmos en C++

Proyecto educativo que permite comprimir y descomprimir archivos desde un menú de terminal. Reúne diez métodos para explorar cómo distintas estrategias representan los mismos datos y cómo cambia el tamaño del resultado según el archivo elegido.

## ¿Qué puedes hacer?

- Elegir uno de diez métodos para comprimir un archivo.
- Recuperar un archivo `.tcmp` sin seleccionar de nuevo el algoritmo.
- Consultar el tamaño original y el tamaño comprimido.
- Ejecutar el proyecto desde Visual Studio Code en macOS, Windows o Linux.

Los métodos trabajan con bytes, por lo que admiten archivos de texto y archivos binarios. El resultado puede ser mayor que el original, especialmente si el archivo ya está comprimido.

## Algoritmos incluidos

| ID | Método | Idea principal |
|---:|---|---|
| 1 | RLE | Guarda la cantidad y el valor de cada secuencia de bytes iguales. |
| 2 | Huffman | Construye un árbol de códigos según la frecuencia de los bytes. |
| 3 | Shannon-Fano | Divide símbolos por frecuencia para generar códigos binarios. |
| 4 | LZW | Sustituye secuencias por códigos de un diccionario. |
| 5 | LZ77 | Usa referencias a coincidencias anteriores. |
| 6 | LZ78 | Representa frases mediante índices y símbolos. |
| 7 | LZSS | Combina bytes literales con referencias a coincidencias. |
| 8 | Codificación aritmética | Reduce intervalos según un modelo de frecuencias. |
| 9 | BWT + MTF + RLE | Reorganiza bytes, convierte posiciones y agrupa repeticiones. |
| 10 | BPE | Reemplaza pares de símbolos por símbolos nuevos. |

## Requisitos

- Un compilador compatible con C++17.
- CMake 3.16 o posterior.
- Visual Studio Code, si deseas usar las tareas del editor.

En macOS se pueden usar las herramientas de línea de comandos de Apple. En Windows se puede usar Visual Studio con las herramientas de C++ o un compilador compatible con CMake. En Linux se puede usar GCC o Clang.

## Ejecutar desde Visual Studio Code

1. Abre la carpeta del proyecto con **Archivo → Abrir carpeta**.
2. Abre la paleta de comandos y selecciona **Tasks: Run Build Task**. También puedes usar **⌘ + Shift + B** en macOS o **Ctrl + Shift + B** en Windows y Linux.
3. La tarea configura CMake, compila el programa y abre el menú en la terminal integrada.

Si VS Code no encuentra `cmake`, instala CMake y vuelve a abrir el editor. El compilador también debe estar disponible para CMake.

## Compilar desde una terminal

Desde la carpeta del proyecto, incluida la terminal integrada de VS Code:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

En macOS y Linux ejecuta

```sh
./build/bin/Release/compresor
```

En Windows, desde PowerShell ejecuta

```powershell
.\build\bin\Release\compresor.exe
```

## Usar el menú

1. Selecciona **1** para comprimir y elige un algoritmo del 1 al 10.
2. Escribe la ruta del archivo de entrada. En el menú, escribe la ruta sin comillas, incluso si contiene espacios.
3. Escribe la ruta de salida o presiona Enter para añadir `.tcmp` al nombre de entrada.
4. Para recuperar un archivo, selecciona **2** e indica la ruta del `.tcmp` y un destino. Usa un nombre de salida distinto si quieres conservar el original.
5. Selecciona **0** para salir.

También puedes pasar argumentos directamente. El siguiente ejemplo usa la ruta de macOS y Linux. En Windows utiliza el ejecutable indicado arriba.

```sh
./build/bin/Release/compresor list
./build/bin/Release/compresor compress 2 archivo.txt archivo.tcmp
./build/bin/Release/compresor decompress archivo.tcmp recuperado.txt
```

## Organización del proyecto

```text
include/                 Declaraciones y utilidades de bytes
src/main.cpp             Menú e interfaz de línea de comandos
src/compressor.cpp       Lectura, escritura y formato .tcmp
src/algorithms.cpp       Selección del algoritmo
src/algorithms/          Implementaciones de los diez métodos
tests/prueba_roundtrip.py Pruebas de compresión y recuperación
.vscode/tasks.json       Tareas de VS Code
CMakeLists.txt           Configuración de compilación
```

El contenedor `.tcmp` guarda el identificador del algoritmo, el tamaño original y una suma de comprobación para detectar errores al recuperar los datos.

## Pruebas

Con Python 3 y el programa compilado en modo Release, ejecuta desde la raíz

```sh
python3 tests/prueba_roundtrip.py
```

En Windows también puedes usar `py tests/prueba_roundtrip.py`. La prueba genera cuatro entradas sintéticas y comprueba la recuperación de bytes con los diez algoritmos. Los archivos de prueba son temporales.

## Alcance

El proyecto está pensado para estudiar técnicas de compresión. Carga los archivos completos en memoria y no está diseñado para archivos que superen la memoria disponible. La compresión no cifra los datos.
