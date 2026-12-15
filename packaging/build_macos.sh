#!/bin/bash
# Build script per macOS

echo "=== Building Scale Trainer per macOS ==="

# Crea directory necessarie
mkdir -p dist
mkdir -p build

# Installa dipendenze
echo "Installing dependencies..."
pip install -r requirements.txt

# Crea l'eseguibile con PyInstaller
echo "Creating macOS app bundle..."

pyinstaller \
    --name="ScaleTrainer" \
    --windowed \
    --onefile \
    --clean \
    --noconfirm \
    --osx-bundle-identifier="com.graziosov.scaletrainer" \
    --add-data="src:src" \
    --add-data="requirements.txt:." \
    src/main.py

# Se hai un'icona, aggiungi: --icon="packaging/macos/icon.icns"

echo "✅ Build completata!"
echo "L'app si trova in: dist/ScaleTrainer.app"