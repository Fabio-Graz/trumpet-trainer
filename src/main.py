"""
Scale Trainer - App per esercizi mnemonici sulle scale musicali
"""
import sys
from PyQt6.QtWidgets import QApplication
from src.views.main_window import MainWindow
from src.utils.logger import setup_logging, info, error


def main():
    """Funzione principale"""
    # Configura il logging
    setup_logging(
        log_level="DEBUG",  # Cambiato in DEBUG per vedere tutti i messaggi
        log_file="logs/scale_trainer.log",  # File di log opzionale
        max_bytes=10 * 1024 * 1024,  # 10 MB
        backup_count=5
    )

    info("Avvio Scale Trainer...")

    app = QApplication(sys.argv)

    # Stile dell'applicazione
    app.setStyle('Fusion')

    # Crea e mostra la finestra principale
    try:
        window = MainWindow()
        window.show()
        info("Finestra principale creata e mostrata")

        # Esegui l'applicazione
        return_code = app.exec()
        info(f"Applicazione terminata con codice: {return_code}")
        sys.exit(return_code)

    except Exception as e:
        error(f"Errore nell'avvio dell'applicazione: {e}")
        raise


if __name__ == "__main__":
    main()