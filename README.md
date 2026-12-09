# Mikroprozessortechnik (MP1)

STM32CubeMX-Projekt für das Board **NUCLEO-F446RE** (STM32F446RE). Gebaut wird mit CMake und Ninja über die VS-Code-Erweiterung **STM32Cube for VS Code**.

## Voraussetzungen

- VS Code mit der Erweiterung **STM32Cube for VS Code** (installiert *STM32Cube Build CMake* mit)
- Das NUCLEO-Board per USB am Rechner (der ST-LINK-Debugger ist auf dem Board)

Die Toolchain (GCC, CMake, Ninja, STM32CubeProgrammer, ST-LINK GDB-Server) lädt die Erweiterung automatisch nach `%LOCALAPPDATA%\stm32cube\bundles`.

## 1. Bauen

**In VS Code:**

1. Den Projektordner öffnen.
2. In der CMake-Leiste das Preset **Debug** wählen (oder **Release**).
3. **Build** klicken oder `F7` drücken.

**Im Terminal:**

```bash
cube-cmake --preset Debug          # konfigurieren
cube-cmake --build --preset Debug  # bauen
```

Das Ergebnis ist `build/Debug/MP1.elf`.

## 2. Flashen

### Variante A: mit Debugger (empfohlen)

1. Im Run-&-Debug-Panel über *Add Configuration…* den Eintrag **STM32Cube: STLink GDB Server** wählen.
2. Mit `F5` wird gebaut, über den ST-LINK geflasht und am Anfang von `main()` angehalten.

### Variante B: nur flashen (Kommandozeile)

```bash
"%LOCALAPPDATA%\stm32cube\bundles\programmer\<version>\bin\STM32_Programmer_CLI.exe" -c port=SWD -w build\Debug\MP1.elf -v -rst
```

| Option        | Bedeutung                                         |
|---------------|---------------------------------------------------|
| `-c port=SWD` | über den ST-LINK verbinden                        |
| `-w <datei>`  | Datei in den Flash schreiben                      |
| `-v`          | Geschriebenes prüfen                              |
| `-rst`        | Controller danach zurücksetzen, Programm startet  |

### Variante C: per Drag & Drop

Das NUCLEO-Board meldet sich als USB-Laufwerk (`NODE_F446RE`). Eine `.bin`- oder `.hex`-Datei, die dorthin kopiert wird, wird automatisch geflasht. Die `.bin`-Datei erzeugt man aus der ELF-Datei mit:

```bash
arm-none-eabi-objcopy -O binary build/Debug/MP1.elf MP1.bin
```

## Fehlerbehebung

- **`CMakeCache.txt directory ... is different than the directory ... where CMakeCache.txt was created`**: Der Build-Ordner stammt von einem anderen Rechner oder Pfad. Den Ordner `build/` löschen und neu konfigurieren.
- **Das Board wird nicht gefunden**: USB-Kabel prüfen (es muss ein Datenkabel sein) und kontrollieren, ob die ST-LINK-LED leuchtet. Gegebenenfalls die ST-LINK-Firmware aktualisieren.
