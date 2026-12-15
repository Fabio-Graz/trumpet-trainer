"""
Manager per le traduzioni dinamiche dell'interfaccia
"""
from PyQt6.QtCore import QObject, pyqtSignal
from typing import Dict, Any, List, Optional


class TranslationManager(QObject):
    """Gestore centrale per le traduzioni dinamiche"""

    # Segnale emesso quando cambia la lingua
    language_changed = pyqtSignal()

    def __init__(self, translator):
        super().__init__()
        self.translator = translator
        self.widgets: Dict[str, List[Dict[str, Any]]] = {}

    def register_widget(self, widget, translation_key: str, property_name: str = "text"):
        """Registra un widget per aggiornamenti dinamici

        Args:
            widget: Il widget Qt da registrare
            translation_key: Chiave di traduzione (es. 'ui.scale_selection')
            property_name: Proprietà da aggiornare ('text', 'title', 'placeholder', etc.)
        """
        if translation_key not in self.widgets:
            self.widgets[translation_key] = []

        self.widgets[translation_key].append({
            'widget': widget,
            'property': property_name
        })

        # Imposta il testo iniziale
        self.update_widget(widget, translation_key, property_name)

    def update_widget(self, widget, translation_key: str, property_name: str):
        """Aggiorna un singolo widget con la traduzione corrente"""
        translated_text = self.translator.tr(translation_key, "")

        if property_name == "text" and hasattr(widget, 'setText'):
            widget.setText(translated_text)
        elif property_name == "title" and hasattr(widget, 'setTitle'):
            widget.setTitle(translated_text)
        elif property_name == "placeholder" and hasattr(widget, 'setPlaceholderText'):
            widget.setPlaceholderText(translated_text)
        elif property_name == "tooltip" and hasattr(widget, 'setToolTip'):
            widget.setToolTip(translated_text)
        elif property_name == "status_tip" and hasattr(widget, 'setStatusTip'):
            widget.setStatusTip(translated_text)

    def update_all_widgets(self):
        """Aggiorna tutti i widget registrati con le traduzioni correnti"""
        for translation_key, widgets_list in self.widgets.items():
            translated_text = self.translator.tr(translation_key, "")

            for widget_info in widgets_list:
                widget = widget_info['widget']
                property_name = widget_info['property']

                if property_name == "text" and hasattr(widget, 'setText'):
                    widget.setText(translated_text)
                elif property_name == "title" and hasattr(widget, 'setTitle'):
                    widget.setTitle(translated_text)
                elif property_name == "placeholder" and hasattr(widget, 'setPlaceholderText'):
                    widget.setPlaceholderText(translated_text)

    def change_language(self, language_code: str):
        """Cambia lingua e aggiorna tutti i widget

        Args:
            language_code: Codice lingua ('it', 'en', 'ru')
        """
        print(f"TranslationManager: Cambio lingua a {language_code}")
        success = self.translator.set_language(language_code)

        if success:
            self.update_all_widgets()
            self.language_changed.emit()
            print(f"TranslationManager: Lingua cambiata, {len(self.widgets)} chiavi aggiornate")
        else:
            print(f"TranslationManager: ERRORE - Impossibile cambiare lingua a {language_code}")

    def clear(self):
        """Pulisce tutti i widget registrati"""
        self.widgets.clear()

    def get_registered_count(self) -> int:
        """Restituisce il numero totale di widget registrati"""
        total = 0
        for widgets_list in self.widgets.values():
            total += len(widgets_list)
        return total