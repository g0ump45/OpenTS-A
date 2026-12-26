package com.opents.game;

import android.app.Activity;
import java.io.*;

final class LauncherText {
    static String language(Activity a) {
        File root = a.getExternalFilesDir(null);
        if (root != null) try (BufferedReader reader = new BufferedReader(new FileReader(new File(root, ".opents-game-language")))) {
            String code = reader.readLine();
            for (String valid : GameLanguage.CODES) if (valid.equals(code)) return valid;
        } catch (IOException ignored) {}
        return "en";
    }

    // English, German, French, Spanish
    private static final String[][] TEXT = {
        {"Invalid Spanish archive.", "Ungültiges spanisches Archiv.", "Archive espagnole non valide.", "Archivo no válido. Elige traduccion_ts-client.rar de nacho-arg."},
        {"Not enough storage for Spanish. Allow about 4 GB free and retry.", "Für Spanisch werden etwa 4 GB benötigt.", "Prévoyez environ 4 Go pour l'espagnol.", "Libera unos 4 GB para instalar el español."},
        {"Update requires HTTPS.", "Updates erfordern HTTPS.", "La mise à jour nécessite HTTPS.", "La actualización requiere HTTPS."},
        {"Release information is too large.", "Versionsinformationen zu groß.", "Informations de version trop volumineuses.", "La información de la versión es demasiado grande."},
        {"No stable release is available.", "Keine stabile Version verfügbar.", "Aucune version stable disponible.", "No hay una versión estable disponible."},
        {"Release has multiple APKs. Please choose one on GitHub.", "Mehrere APKs verfügbar. Bitte auf GitHub auswählen.", "Plusieurs APK disponibles. Choisissez-en un sur GitHub.", "Hay varios APK. Elige uno en GitHub."},
        {"This release has no APK attached.", "Für diese Version gibt es keine APK.", "Aucun APK pour cette version.", "Esta versión no incluye ningún APK."},
        {"Not enough free space for this update.", "Nicht genug Speicherplatz für das Update.", "Espace insuffisant pour cette mise à jour.", "No hay espacio suficiente para actualizar."},
        {"APK size does not match the release.", "Falsche APK-Größe.", "Taille de l'APK incorrecte.", "El tamaño del APK no coincide."},
        {"APK download is incomplete.", "APK unvollständig heruntergeladen.", "Téléchargement de l'APK incomplet.", "Descarga del APK incompleta."},
        {"APK checksum does not match the release.", "Prüfsumme der APK stimmt nicht überein.", "Somme de contrôle de l'APK incorrecte.", "La suma de verificación del APK no coincide."},
        {"APK is not a newer OpenTS-A update.", "Keine neuere Version von OpenTS-A.", "Ce fichier ne contient pas une version plus récente.", "El APK no es una versión más reciente."},
        {"APK signing certificate does not match this installation.", "APK-Signatur stimmt nicht überein.", "La signature de l'APK ne correspond pas.", "El certificado del APK no coincide."},
        {"Reading ZIP. Large archives can take a few minutes...", "ZIP wird gelesen. Dies kann einige Minuten dauern.", "Lecture du ZIP. Cela peut prendre quelques minutes.", "Leyendo el ZIP. Puede tardar unos minutos."},
        {"Not enough memory to unpack game files. Close other apps and retry.", "Zu wenig Speicher. Andere Apps schließen und erneut versuchen.", "Mémoire insuffisante. Fermez les autres applications et réessayez.", "Memoria insuficiente. Cierra otras aplicaciones y vuelve a intentarlo."},
        {"Spanish language", "Spanisch", "Espagnol", "Español"},
        {"Spanish download link", "Spanischer Downloadlink", "Lien espagnol", "Enlace de descarga en español"},
        {"Install game files", "Spieldateien installieren", "Installer les fichiers du jeu", "Instalar archivos del juego"},
        {"Game language: ", "Spielsprache: ", "Langue du jeu : ", "Idioma del juego: "},
        {"Download freeware game files", "Kostenlose Spieldateien laden", "Télécharger les fichiers gratuits", "Descargar archivos gratuitos"},
        {"Choose folder", "Ordner wählen", "Dossier", "Elegir carpeta"},
        {"Choose ZIP", "ZIP wählen", "Choisir un ZIP", "Elegir ZIP"},
        {"Choose ZIP/RAR", "ZIP/RAR wählen", "Choisir ZIP/RAR", "Elegir ZIP/RAR"},
        {"Back", "Zurück", "Retour", "Volver"},
        {"Choose game language", "Spielsprache wählen", "Choisir la langue du jeu", "Elegir idioma del juego"},
        {"Cancel", "Abbrechen", "Annuler", "Cancelar"},
        {"Close game", "Spiel schließen", "Fermer le jeu", "Cerrar juego"},
        {"Download", "Herunterladen", "Télécharger", "Descargar"},
        {"Cancel download", "Download abbrechen", "Annuler le téléchargement", "Cancelar descarga"},
        {"Preparing game-file download...", "Download wird vorbereitet…", "Préparation du téléchargement…", "Preparando descarga…"},
        {"Finding game files...", "Spieldateien werden gesucht…", "Recherche des fichiers du jeu…", "Buscando archivos del juego…"},
        {"Phone game storage is unavailable.", "Kein Zugriff auf den Spielspeicher.", "Stockage du jeu inaccessible.", "Almacenamiento del juego no disponible."},
        {"Check for updates on startup", "Beim Start nach Updates suchen", "Rechercher les mises à jour au démarrage", "Buscar actualizaciones al iniciar"},
        {"Check for updates", "Nach Updates suchen", "Rechercher les mises à jour", "Buscar actualizaciones"},
        {"Download update", "Update herunterladen", "Télécharger la mise à jour", "Descargar actualización"},
        {"Download missing movies", "Fehlende Videos laden", "Télécharger les vidéos manquantes", "Descargar vídeos que faltan"},
        {"Install downloaded update", "Heruntergeladenes Update installieren", "Installer la mise à jour téléchargée", "Instalar actualización descargada"},
        {"Allow OpenTS-A updates", "OpenTS-A-Updates zulassen", "Autoriser les mises à jour d’OpenTS-A", "Permitir actualizaciones de OpenTS-A"},
        {"Open settings", "Einstellungen öffnen", "Ouvrir les paramètres", "Abrir ajustes"},
        {"Enable Allow from this source in Android settings, then return here to install the verified update.", "Erlaube diese Quelle in den Android-Einstellungen und kehre zurück, um das geprüfte Update zu installieren.", "Autorisez cette source dans les paramètres Android, puis revenez ici pour installer la mise à jour vérifiée.", "Permite esta fuente en los ajustes de Android y vuelve aquí para instalar la actualización verificada."},
        {"Checking published GitHub releases...", "GitHub-Versionen werden geprüft…", "Recherche de versions sur GitHub…", "Buscando versiones en GitHub…"},
        {"Download verified. Ready to install.", "Download geprüft. Bereit zur Installation.", "Téléchargement vérifié. Installation possible.", "Descarga verificada. Lista para instalar."},
        {"Installed: ", "Installiert: ", "Version installée : ", "Versión instalada: "},
        {"Available: ", "Verfügbar: ", "Version disponible : ", "Versión disponible: "},
        {"You are up to date.", "Deine Version ist aktuell.", "Votre jeu est à jour.", "Tienes la última versión."},
        {"Downloading update: ", "Update wird geladen: ", "Téléchargement de la mise à jour : ", "Descargando actualización: "},
        {"Update stopped: ", "Update gestoppt: ", "Mise à jour interrompue : ", "Actualización detenida: "},
        {"Could not install update: ", "Installation fehlgeschlagen: ", "Échec de l’installation : ", "Error al instalar: "},
        {"Could not check for updates: ", "Updateprüfung fehlgeschlagen: ", "Échec de la recherche : ", "Error al buscar actualizaciones: "},
        {"Download size: ", "Downloadgröße: ", "Taille du téléchargement : ", "Tamaño de la descarga: "},
        {" MB. Android will ask you to confirm installation. Game files and saves are kept.", " MB. Android bittet um Bestätigung. Spieldateien und Spielstände bleiben erhalten.", " Mo. Android demandera confirmation. Fichiers et sauvegardes seront conservés.", " MB. Android pedirá confirmación. Se conservarán los archivos y partidas."},
        {"Start", "Wähle die Sprache und lade die Dateien herunter oder importiere einen Ordner oder eine ZIP-Datei. Einstellungen und Spielstände bleiben erhalten. Nutze WLAN und lass diesen Bildschirm geöffnet.", "Choisissez la langue, puis téléchargez les fichiers ou importez un dossier ou un ZIP. Paramètres et sauvegardes conservés. Utilisez le Wi-Fi et gardez cet écran ouvert.", "Elige el idioma y descarga los archivos o importa una carpeta, ZIP o el RAR de nacho-arg. Se conservarán los ajustes y partidas. Usa wifi y mantén esta pantalla abierta."},
        {"Summary", "Deutsche Menüs, Stimmen und Videos. Einige Namen bleiben auf Englisch. Download ca. 2,05 GB. 4,5 GB freier Speicher erforderlich.", "Textes, voix et vidéos en français. Environ 1,68 Go à télécharger. Prévoyez 3,5 Go libres.", "Textos, voces y vídeos en español de nacho-arg. Firestorm usa subtítulos y puede incluir contenido en inglés. Descarga de unos 1,69 GB. Deja 4 GB libres."},
        {"Source", "Gemeinsame Dateien von C&C Communications Center und Tore. Nutze WLAN und lass diesen Bildschirm geöffnet.", "Données françaises vérifiées. Utilisez le Wi-Fi et gardez cet écran ouvert.", "Archivos comunes de C&C Communications Center y Tore. Usa wifi y mantén esta pantalla abierta. Si falla la descarga de la traducción, elige el RAR original en «Elegir ZIP/RAR»."},
        {"Install?", "Deutsch installieren?", "Installer le français ?", "¿Instalar español?"},
        {"Import stopped: ", "Import gestoppt: ", "Importation interrompue : ", "Importación detenida: "},
        {"Setup stopped: ", "Installation gestoppt: ", "Installation interrompue : ", "Instalación detenida: "},
        {"Completed packages and partial downloads are kept.", "Vollständige und angefangene Downloads bleiben erhalten.", "Téléchargements complets et partiels conservés.", "Se conservan las descargas completas y parciales. Si falla MediaFire, usa «Elegir ZIP/RAR» con traduccion_ts-client.rar."},
        {"Download cancelled.", "Download abgebrochen.", "Téléchargement annulé.", "Descarga cancelada."},
        {"Installed ", "Dateien installiert: ", "Fichiers installés : ", "Archivos instalados: "},
        {"Imported ", "Dateien importiert: ", "Fichiers importés : ", "Archivos importados: "},
        {"Reopen", "Schließe das Spiel und öffne OpenTS-A erneut.", "Fermez le jeu et relancez OpenTS-A.", "Cierra el juego y vuelve a abrir OpenTS-A."},
        {"Retry import", "Kopierte Dateien bleiben erhalten. Wähle die Quelle erneut.", "Fichiers copiés conservés. Sélectionnez à nouveau la source.", "Se conservan los archivos copiados. Vuelve a elegir el origen."},
        {"Connecting: ", "Verbinden: ", "Connexion : ", "Conectando: "},
        {"Downloading ", "Download: ", "Téléchargement : ", "Descargando: "},
        {"Checking ", "Prüfung: ", "Vérification : ", "Verificando: "},
        {"Unpacking ", "Entpacken: ", "Extraction : ", "Extrayendo: "},
        {"Installing ", "Installation: ", "Installation : ", "Instalando: "},
        {"Retrying ", "Neuer Versuch: ", "Nouvelle tentative : ", "Reintentando: "},
        {"Reading compressed game data...", "Komprimierte Spieldaten werden gelesen…", "Lecture des données compressées…", "Leyendo datos comprimidos…"},
        {"Finding Spanish language download...", "Spanisch wird gesucht…", "Recherche de la traduction espagnole…", "Buscando la traducción al español…"},
        {"Open the Spanish download in your browser, then choose the downloaded RAR.", "Öffne den Download im Browser und wähle die RAR-Datei.", "Ouvrez le téléchargement dans le navigateur et choisissez le RAR.", "Abre la descarga en el navegador y selecciona el RAR descargado."}
    };

    static String get(String code, String text) {
        int col = "de".equals(code) ? 1 : "fr".equals(code) ? 2 : "es".equals(code) ? 3 : 0;
        if (col != 0 && text != null) for (String[] row : TEXT) {
            if (text.equals(row[0])) return row[col];
            if (row[0].endsWith(" ") && text.startsWith(row[0])) return row[col] + text.substring(row[0].length()).replace("Spanish language",get(code,"Spanish language")).replace("Spanish download link",get(code,"Spanish download link"));
        }
        return text;
    }
}
