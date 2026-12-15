# Scale Trainer - Packaging

## Build per macOS:
```bash
cd packaging
python build.py
```

## Build per Windows (su Windows):
```bash
cd packaging
python build.py
```

## Build per Linux:
```bash
cd packaging
python build.py
```

## Icone:
- macOS: `packaging/macos/icon.icns` (512x512)
- Windows: `packaging/windows/icon.ico` (multi-size: 16x16, 32x32, 48x48, 256x256)
```

### **5. Comandi per buildare:**

```bash
# Installa dipendenze di build
pip install -r packaging/requirements-build.txt

# Esegui build
cd packaging
python build.py