#!/bin/bash
# Build script per Linux

echo "=== Building Scale Trainer per Linux ==="

# Crea directory necessarie
mkdir -p dist
mkdir -p build

# Installa dipendenze
echo "Installing dependencies..."
pip install -r requirements.txt

# Crea l'eseguibile con PyInstaller
echo "Creating Linux executable..."

pyinstaller \
    --name="scaletrainer" \
    --onefile \
    --clean \
    --noconfirm \
    --add-data="src:src" \
    --add-data="requirements.txt:." \
    src/main.py

echo "✅ Build completata!"
echo "L'eseguibile si trova in: dist/scaletrainer"
echo ""
echo "Per eseguire: ./dist/scaletrainer"