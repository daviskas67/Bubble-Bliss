# 🫧 Bubble Bliss

**Frutiger Aero** interactive bubble-popping relaxation app for Windows.

Sit back, watch colourful glossy bubbles float across a dreamy gradient sky,
and pop them with a click. Leaves, light rays, water ripples, sparkles —
all wrapped in that nostalgic mid-2000s glassy aesthetic.

---

## 🇬🇧 English — Build Instructions

### Requirements
- Windows 10 / 11 (64-bit)
- [Visual Studio 2022 Build Tools](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022)
  (or full Visual Studio 2022) with the **Desktop development with C++** workload.

### Build

Open a **Developer Command Prompt for VS 2022** (x64) and run:

```cmd
cl.exe /EHsc /std:c++17 /O2 /MD bubble_bliss.cpp /link /SUBSYSTEM:WINDOWS gdiplus.lib user32.lib gdi32.lib dwmapi.lib
```

The executable `bubble_bliss.exe` will be produced in the current directory.

### Run
Just double-click `bubble_bliss.exe`. Click on bubbles to pop them.

---

## 🇷🇺 Русский — Инструкция по сборке

### Требования
- Windows 10 / 11 (64-bit)
- [Visual Studio 2022 Build Tools](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022)
  (или полная Visual Studio 2022) с нагрузкой **Разработка классических приложений на C++**.

### Сборка

Откройте **Командную строку разработчика для VS 2022** (x64) и выполните:

```cmd
cl.exe /EHsc /std:c++17 /O2 /MD bubble_bliss.cpp /link /SUBSYSTEM:WINDOWS gdiplus.lib user32.lib gdi32.lib dwmapi.lib
```

Исполняемый файл `bubble_bliss.exe` появится в текущей папке.

### Запуск
Просто запустите `bubble_bliss.exe`. Кликайте по пузырькам, чтобы лопать их.

---

## 🎨 Frutiger Aero features
- Translucent glass window with layered transparency
- Glossy gradient bubbles with rainbow sheen
- Floating Frutiger Aero leaves
- Animated water ripples
- Sweeping light rays and sparkles
- Custom bubble cursor and window icon
