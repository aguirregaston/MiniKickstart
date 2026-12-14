# 🎛️ MiniKickstart

Plugin de efecto **VST3** minimalista de sidechain / volume shaper sincronizado al tempo (estilo *Kickstart*), desarrollado en **C++** con el framework **JUCE** y pensado para **FL Studio** y otros DAWs compatibles con VST3.

---

## ✨ Características

- **Sincronización automática al tempo (DAW Sync):** Lee la posición musical (`PPQ`) del host para mantener el bombeo siempre a tiempo.
- **Control de Mix (Dry/Wet):** Ajusta la intensidad del efecto desde `0%` hasta `100%`.
- **Control de Curve:** Moldea la curva exponencial de recuperación del volumen.
- **Selector de Rate:** Subdivisiones rítmicas en `1/1`, `1/2`, `1/4` y `1/8`.
- **Interfaz minimalista en tiempo real:** Visualizador de envolvente con indicador de reproducción (playhead) y suavizado interno para evitar clics o artefactos de audio.

---

## 📦 Instalación rápida (Windows / FL Studio)

Si descargaste la versión compilada desde la sección **Releases**:

1. Descomprime el archivo `.zip` para obtener la carpeta `MiniKickstart.vst3`.
2. Copia `MiniKickstart.vst3` en la carpeta estándar de plugins VST3 de Windows:
   ```text
   C:\Program Files\Common Files\VST3
   ```
3. Abre **FL Studio** y ve a **Options** → **Manage plugins**.
4. Haz clic en **Find installed plugins** para escanearlo y cárgalo en cualquier canal del Mixer.

---

## 🛠️ Cómo compilar desde el código fuente

### Requisitos previos
- [Git](https://git-scm.com/)
- [CMake](https://cmake.org/) (versión 3.22 o superior)
- **Visual Studio 2022** con la carga de trabajo *Desarrollo para el escritorio con C++* (Windows) o **Xcode** (macOS).

### Pasos de compilación

1. Clona este repositorio junto con el submódulo de JUCE:
   ```bash
   git clone --recursive https://github.com/TU-USUARIO/MiniKickstart.git
   cd MiniKickstart
   ```
   *(Si ya lo clonaste sin `--recursive`, ejecuta: `git submodule update --init --recursive`)*

2. Configura y compila el proyecto en modo **Release**:
   ```bash
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release
   ```

3. Una vez finalizada la compilación, encontrarás el plugin listo en:
   ```text
   build/MiniKickstart_artefacts/Release/VST3/MiniKickstart.vst3
   ```

---

## 📁 Estructura del proyecto

```text
MiniKickstart/
├── CMakeLists.txt          # Configuración de compilación con CMake y JUCE
├── JUCE/                   # Submódulo oficial del framework JUCE
└── Source/
    ├── PluginProcessor.h   # Definición del motor DSP y parámetros (APVTS)
    ├── PluginProcessor.cpp # Procesamiento de audio y cálculo de envolvente
    ├── PluginEditor.h      # Definición de la interfaz gráfica
    └── PluginEditor.cpp    # Renderizado de la curva y controles visuales
```

---

## 📄 Licencia

Este proyecto se distribuye bajo la licencia **MIT** (nota: el framework JUCE incluido como submódulo mantiene sus propios términos de licencia GPLv3 / comercial).