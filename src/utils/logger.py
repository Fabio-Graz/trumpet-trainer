"""
Sistema di logging professionale per Scale Trainer
"""
import logging
import logging.handlers
import os
from pathlib import Path
from typing import Optional


class ScaleTrainerLogger:
    """Logger professionale per Scale Trainer"""

    # Singleton instance
    _instance = None
    _initialized = False

    def __new__(cls):
        if cls._instance is None:
            cls._instance = super().__new__(cls)
        return cls._instance

    def __init__(self):
        if not self._initialized:
            self._initialized = True
            self.logger = None
            self.log_level = logging.INFO
            self.log_file = None
            self.max_bytes = 10 * 1024 * 1024  # 10 MB
            self.backup_count = 5  # Mantieni 5 file di backup
            self._setup_logger()

    def _setup_logger(self):
        """Configura il logger"""
        self.logger = logging.getLogger('scale_trainer')
        self.logger.setLevel(self.log_level)

        # Rimuovi tutti gli handler esistenti
        for handler in self.logger.handlers[:]:
            self.logger.removeHandler(handler)

        # Formatter
        formatter = logging.Formatter(
            '%(asctime)s - %(name)s - %(levelname)s - %(message)s',
            datefmt='%Y-%m-%d %H:%M:%S'
        )

        # Console handler (sempre attivo)
        console_handler = logging.StreamHandler()
        console_handler.setLevel(self.log_level)
        console_handler.setFormatter(formatter)
        self.logger.addHandler(console_handler)

        # File handler (se configurato)
        if self.log_file:
            self._setup_file_handler(formatter)

    def _setup_file_handler(self, formatter):
        """Configura il file handler con rotazione"""
        try:
            # Crea directory se non esiste
            log_dir = os.path.dirname(self.log_file)
            if log_dir:
                Path(log_dir).mkdir(parents=True, exist_ok=True)

            # File handler con rotazione
            file_handler = logging.handlers.RotatingFileHandler(
                self.log_file,
                maxBytes=self.max_bytes,
                backupCount=self.backup_count,
                encoding='utf-8'
            )
            file_handler.setLevel(self.log_level)
            file_handler.setFormatter(formatter)
            self.logger.addHandler(file_handler)

        except Exception as e:
            print(f"Errore nella configurazione del file logger: {e}")

    def configure(self,
                  log_level: str = "INFO",
                  log_file: Optional[str] = None,
                  max_bytes: int = 10 * 1024 * 1024,
                  backup_count: int = 5):
        """Configura il logger"""
        # Mappa livello stringa a costante logging
        level_map = {
            "DEBUG": logging.DEBUG,
            "INFO": logging.INFO,
            "WARNING": logging.WARNING,
            "ERROR": logging.ERROR,
            "CRITICAL": logging.CRITICAL
        }

        self.log_level = level_map.get(log_level.upper(), logging.INFO)
        self.log_file = log_file
        self.max_bytes = max_bytes
        self.backup_count = backup_count

        # Riconfigura il logger
        self._setup_logger()

    def debug(self, msg: str, *args, **kwargs):
        """Log a livello DEBUG"""
        if self.logger:
            self.logger.debug(msg, *args, **kwargs)

    def info(self, msg: str, *args, **kwargs):
        """Log a livello INFO"""
        if self.logger:
            self.logger.info(msg, *args, **kwargs)

    def warning(self, msg: str, *args, **kwargs):
        """Log a livello WARNING"""
        if self.logger:
            self.logger.warning(msg, *args, **kwargs)

    def error(self, msg: str, *args, **kwargs):
        """Log a livello ERROR"""
        if self.logger:
            self.logger.error(msg, *args, **kwargs)

    def critical(self, msg: str, *args, **kwargs):
        """Log a livello CRITICAL"""
        if self.logger:
            self.logger.critical(msg, *args, **kwargs)

    def exception(self, msg: str, *args, **kwargs):
        """Log un'eccezione"""
        if self.logger:
            self.logger.exception(msg, *args, **kwargs)


# Singleton globale
logger = ScaleTrainerLogger()


def setup_logging(log_level: str = "INFO",
                  log_file: Optional[str] = None,
                  max_bytes: int = 10 * 1024 * 1024,
                  backup_count: int = 5):
    """
    Funzione di convenienza per configurare il logging

    Args:
        log_level: Livello di logging (DEBUG, INFO, WARNING, ERROR, CRITICAL)
        log_file: Percorso del file di log (opzionale)
        max_bytes: Dimensione massima file prima della rotazione
        backup_count: Numero di file di backup da mantenere
    """
    logger.configure(log_level, log_file, max_bytes, backup_count)
    logger.info(f"Logging configurato - Livello: {log_level}, File: {log_file or 'console only'}")


# Funzioni di convenienza per uso diretto
def debug(msg: str, *args, **kwargs):
    logger.debug(msg, *args, **kwargs)


def info(msg: str, *args, **kwargs):
    logger.info(msg, *args, **kwargs)


def warning(msg: str, *args, **kwargs):
    logger.warning(msg, *args, **kwargs)


def error(msg: str, *args, **kwargs):
    logger.error(msg, *args, **kwargs)


def critical(msg: str, *args, **kwargs):
    logger.critical(msg, *args, **kwargs)


def exception(msg: str, *args, **kwargs):
    logger.exception(msg, *args, **kwargs)