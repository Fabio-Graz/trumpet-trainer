#!/usr/bin/env python3
"""
Test del sistema di internazionalizzazione
"""
import sys

sys.path.insert(0, 'src')

from utils.i18n import get_translator
from utils.config import Config


def test_translations():
    """Testa le traduzioni in tutte le lingue"""
    translator = get_translator()

    print("=== Test Sistema di Traduzione ===")

    # Test italiano
    translator.set_language('it')
    print(f"\nItaliano:")
    print(f"  Titolo: {translator.tr('app.title')}")
    print(f"  Impostazioni: {translator.tr('app.settings')}")
    print(f"  Scala Do: {translator.tr('scales.c_major')}")

    # Test inglese
    translator.set_language('en')
    print(f"\nInglese:")
    print(f"  Title: {translator.tr('app.title')}")
    print(f"  Settings: {translator.tr('app.settings')}")
    print(f"  C major: {translator.tr('scales.c_major')}")

    # Test russo
    translator.set_language('ru')
    print(f"\nRusso:")
    print(f"  Заголовок: {translator.tr('app.title')}")
    print(f"  Настройки: {translator.tr('app.settings')}")
    print(f"  До мажор: {translator.tr('scales.c_major')}")

    print("\n=== Test Completato ===")


def test_config():
    """Testa la configurazione delle lingue"""
    print("\n=== Test Configurazione ===")
    config = Config()

    # Salva diverse lingue
    for lang in ['it', 'en', 'ru']:
        config.set('language', lang)
        print(f"Lingua salvata: {lang}, Lettura: {config.get('language')}")

    # Ripristina italiano
    config.set('language', 'it')
    print(f"Lingua finale: {config.get('language')}")


if __name__ == "__main__":
    test_translations()
    test_config()