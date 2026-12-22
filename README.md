# Spliffly

Efecto VST3 para Windows que lleva melodías y acordes a la escala que elijas y les suma resonancia.

- **Color de 0 a 100:** mezcla el sonido original con el afinado.
- **Color de 100 a 200:** suma resonancia en las notas de la escala.
- **Tónica, escala y 12 notas:** eligen a dónde va cada frecuencia.
- **Rango:** limita el efecto entre 100 Hz y 6 kHz.

En desarrollo: la interfaz definitiva todavía no está incluida. El diseño está en [`docs/mockup/index.html`](docs/mockup/index.html).

## Instalar

Seguí los pasos de [INSTALAR.md](INSTALAR.md). El plugin compilado se descarga desde la última ejecución de **Actions**.

## Compilar

Requiere CMake 3.22 o superior y un compilador con C++20. JUCE y Catch2 se descargan solos.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Probar el sonido sin un DAW

En macOS, con un WAV propio:

```bash
./prueba-sonido/probar.sh archivo.wav E penta-menor
```
