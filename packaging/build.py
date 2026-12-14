#!/usr/bin/env python3
"""
Script per buildare Scale Trainer per diverse piattaforme
"""
import os
import sys
import subprocess
import platform
from pathlib import Path

def build_for_current_platform():
    """Build per la piattaforma corrente"""
    system = platform.system().lower()
    
    if system == "darwin":
        build_macos()
    elif system == "windows":
        build_windows()
    elif system == "linux":
        build_linux()
    else:
        print(f"Piattaforma non supportata: {system}")
        sys.exit(1)

def build_macos():
    """Build per macOS"""
    print("Building per macOS...")
    
    # Configurazione specifica macOS
    icon_path = "packaging/macos/icon.icns" if os.path.exists("packaging/macos/icon.icns") else None
    
    pyinstaller_cmd = [
        "pyinstaller",
        "--name=TrumpetTrainer",
        "--windowed",  # No console
        "--onefile",
        "--clean",
        "--noconfirm",
    ]
    
    if icon_path:
        pyinstaller_cmd.extend(["--icon", icon_path])
    
    # Info.plist personalizzato per macOS
    pyinstaller_cmd.extend([
        "--osx-bundle-identifier=com.graziosov.trumpettrainer",
        f"--add-data=src:src",
        f"--add-data=requirements.txt:.",
        "src/main.py"
    ])
    
    subprocess.run(pyinstaller_cmd)

def build_windows():
    """Build per Windows"""
    print("Building per Windows...")
    
    icon_path = "packaging/windows/icon.ico" if os.path.exists("packaging/windows/icon.ico") else None
    
    pyinstaller_cmd = [
        "pyinstaller",
        "--name=TrumpetTrainer",
        "--windowed",
        "--onefile",
        "--clean",
        "--noconfirm",
    ]
    
    if icon_path:
        pyinstaller_cmd.extend(["--icon", icon_path])
    
    pyinstaller_cmd.extend([
        f"--add-data=src;src",
        f"--add-data=requirements.txt;.",
        "src/main.py"
    ])
    
    subprocess.run(pyinstaller_cmd)

def build_linux():
    """Build per Linux"""
    print("Building per Linux...")
    
    pyinstaller_cmd = [
        "pyinstaller",
        "--name=trumpettrainer",
        "--onefile",
        "--clean",
        "--noconfirm",
        f"--add-data=src:src",
        f"--add-data=requirements.txt:.",
        "src/main.py"
    ]
    
    subprocess.run(pyinstaller_cmd)

def create_spec_file():
    """Crea file .spec per personalizzazioni avanzate"""
    spec_content = """# -*- mode: python ; coding: utf-8 -*-

block_cipher = None

a = Analysis(
    ['src/main.py'],
    pathex=[],
    binaries=[],
    datas=[
        ('src', 'src'),
        ('requirements.txt', '.'),
    ],
    hiddenimports=[
        'PyQt6',
        'PyQt6.QtCore',
        'PyQt6.QtGui',
        'PyQt6.QtWidgets',
    ],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[],
    noarchive=False,
)

pyz = PYZ(a.pure)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.zipfiles,
    a.datas,
    [],
    name='TrumpetTrainer',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    upx_exclude=[],
    runtime_tmpdir=None,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
)

# Per macOS app bundle
if sys.platform == 'darwin':
    app = BUNDLE(
        exe,
        name='TrumpetTrainer.app',
        icon='packaging/macos/icon.icns',
        bundle_identifier='com.graziosov.trumpettrainer',
        info_plist={
            'CFBundleName': 'Trumpet Trainer',
            'CFBundleDisplayName': 'Trumpet Trainer',
            'CFBundleVersion': '0.2.0',
            'CFBundleShortVersionString': '0.2.0',
            'NSHighResolutionCapable': 'True',
        },
    )
"""
    
    with open("ScaleTrainer.spec", "w") as f:
        f.write(spec_content)

def main():
    """Funzione principale"""
    print("=== Scale Trainer Build System ===")
    print(f"Piattaforma corrente: {platform.system()}")
    
    # Crea directory necessarie
    os.makedirs("dist", exist_ok=True)
    os.makedirs("build", exist_ok=True)
    os.makedirs("packaging/macos", exist_ok=True)
    os.makedirs("packaging/windows", exist_ok=True)
    os.makedirs("packaging/linux", exist_ok=True)
    
    # Crea file .spec
    create_spec_file()
    
    # Build per piattaforma corrente
    build_for_current_platform()
    
    print("\n✅ Build completata!")
    print(f"L'eseguibile si trova in: dist/")

if __name__ == "__main__":
    main()
