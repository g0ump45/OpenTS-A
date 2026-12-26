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

    private static String russian(String text) {
        switch (text) {
            case "Finding game files...": return "Поиск файлов игры…";
            case "Reading ZIP. Large archives can take a few minutes...": return "Чтение ZIP. Для больших архивов потребуется несколько минут…";
            case "Checking published GitHub releases...": return "Проверка выпусков на GitHub…";
            case "You are up to date.": return "Установлена последняя версия.";
            case "Download missing movies": return "Скачать недостающие ролики";
            case "Back": return "Назад";
            case "Cancel": return "Отмена";
            case "Download": return "Скачать";
            case "Open settings": return "Открыть настройки";
            case "Back to game": return "Вернуться в игру";
            case "Back to lobby": return "Вернуться в лобби";
            case "Download cancelled.": return "Загрузка отменена.";
            case "Install game files": return "Установка файлов игры";
            case "Choose your game language, then download the freeware files or import an installation folder or ZIP.\n\nPhone settings and saves are kept. Use Wi-Fi for downloads and keep this screen open.": return "Выберите язык игры. Затем скачайте игровые файлы или импортируйте папку с установленной игрой либо ZIP.\n\nНастройки и сохранения останутся на телефоне. Для загрузки используйте Wi-Fi и держите этот экран открытым.";
            case "Choose game language": return "Выбор языка игры";
            case "Download freeware game files": return "Скачать игровые файлы";
            case "Choose folder": return "Выбрать папку";
            case "Choose ZIP": return "Выбрать ZIP-архив";
            case "Close game": return "Закрыть игру";
            case "Cancel download": return "Отменить загрузку";
            case "Phone game storage is unavailable.": return "Хранилище игровых файлов недоступно.";
            case "Import the folder of your installed Russian Tiberian Sun and Firestorm copy, or a ZIP of that folder. Select a source that includes TIBSUN.MIX and the Russian language files. After the import, close and reopen OpenTS-A.": return "Выберите папку с установленной русской версией Tiberian Sun и Firestorm или ZIP с этой папкой. В источнике должны быть TIBSUN.MIX и файлы русской локализации. После импорта закройте и снова запустите OpenTS-A.";
            case "English game text, voices and movies. About 1.24 GB to download; allow 2.5 GB free.": return "Английские тексты, озвучка и ролики. Размер загрузки около 1,24 ГБ. Освободите 2,5 ГБ.";
            case "Spanish game text, voices and movies from nacho-arg\\'s community translation. Firestorm movies use Spanish subtitles; some expansion content may remain English. Android touch-settings menus remain English. About 1.69 GB to download; allow 4 GB free.": return "Испанские тексты, озвучка и ролики из перевода nacho-arg. Ролики Firestorm с испанскими субтитрами. Часть дополнения и меню сенсорных настроек могут остаться на английском. Размер загрузки около 1,69 ГБ. Освободите 4 ГБ.";
            case "German menus, voices and movies; unit names from the source client remain English. About 2.05 GB to download; allow 4.5 GB free. Only shared files and German data are downloaded.": return "Немецкие меню, озвучка и ролики. Названия юнитов из исходного клиента остаются на английском. Загружаются общие и немецкие файлы. Размер загрузки около 2,05 ГБ. Освободите 4,5 ГБ.";
            case "French text, voices and movies. About 1.68 GB to download; allow 3.5 GB free. Only French game data is downloaded.": return "Французские тексты, озвучка и ролики. Загружается французский комплект. Размер загрузки около 1,68 ГБ. Освободите 3,5 ГБ.";
            case "Only the selected language and shared game files are downloaded. Folder and ZIP imports keep the language files supplied in your installation.": return "Скачиваются файлы выбранного языка и общие файлы. При импорте папки или ZIP используется локализация из вашей копии игры.";
            case "Finding game files…": return "Поиск игровых файлов…";
            case "Shared files come from C&C Communications Center and Tore. Spanish uses nacho-arg\\'s translation; German and French use verified game-data downloads. Use Wi-Fi and keep this screen open. Interrupted downloads can be resumed.": return "Общие файлы загружаются с C&C Communications Center и сервера Tore. Для испанского используется перевод nacho-arg, для немецкого и французского — проверенные комплекты игровых файлов. Используйте Wi-Fi и держите этот экран открытым. Прерванную загрузку можно продолжить.";
            case "Preparing game-file download…": return "Подготовка к загрузке…";
            case "Not enough memory to unpack game files. Close other apps and retry.": return "Не хватает памяти для распаковки игровых файлов. Закройте другие приложения и повторите попытку.";
            case "Folder is too large. Select the game\\'s own installation folder.": return "Слишком большая папка. Выберите папку с установленной игрой.";
            case "Cannot read the selected folder.": return "Не удалось прочитать выбранную папку.";
            case "Too many files. Select the game\\'s own installation folder.": return "Слишком много файлов. Выберите папку с установленной игрой.";
            case "Invalid source filename.": return "Недопустимое имя исходного файла.";
            case "Reading ZIP. Large archives can take a few minutes…": return "Чтение ZIP. Большой архив может открываться несколько минут…";
            case "Cannot open ZIP.": return "Не удалось открыть ZIP.";
            case "ZIP is too large.": return "Слишком большой ZIP.";
            case "ZIP contains too many entries.": return "Слишком много записей в ZIP.";
            case "ZIP contains duplicate paths.": return "В ZIP есть повторяющиеся пути.";
            case "ZIP has invalid or oversized game files.": return "В ZIP есть некорректные или слишком большие игровые файлы.";
            case "Not enough free space to import this ZIP.": return "Не хватает свободного места для импорта этого ZIP.";
            case "Cannot finish game-file import. Retry the import.": return "Не удалось завершить импорт. Повторите попытку.";
            case "Cannot start game-file setup. Retry the operation.": return "Не удалось запустить установку игровых файлов. Повторите попытку.";
            case "Host IP address": return "IP-адрес создателя лобби";
            case "Give the public IPv4 address to the internet player. Lookup uses api.ipify.org over HTTPS. A VPN can change the address shown; this is not a port-reachability test.": return "Передайте публичный IPv4 игроку, который подключается через интернет. Адрес определяется через api.ipify.org по HTTPS. VPN может изменить результат. Доступность портов при этом не проверяется.";
            case "Copy public IP": return "Копировать публичный IP";
            case "IP address copied": return "IP-адрес скопирован";
            case "Refresh addresses": return "Обновить адреса";
            case "Router setup: forward UDP 49152 and 49153 to the host phone. The guest also needs UDP 49153 forwarded. Local addresses below are for LAN/router setup, not internet joining.": return "В роутере создателя лобби перенаправьте UDP-порты 49152 и 49153 на его телефон. На стороне гостя перенаправьте UDP 49153. Локальные адреса ниже пригодятся для игры в локальной сети и настройки роутера.";
            case "Public IPv4: checking…": return "Публичный IPv4: определение адреса…";
            case "Local IPv4 addresses: checking…": return "Локальные IPv4: определение адресов…";
            case "Local IPv4 addresses:": return "Локальные адреса IPv4:";
            case "Unavailable": return "Недоступны";
            case "Public IPv4 unavailable. Check internet access and retry, or read the WAN address in your router settings.": return "Публичный IPv4 недоступен. Проверьте подключение и повторите попытку. Узнать WAN-адрес также можно в настройках роутера.";
            case "Check for updates on startup": return "Проверять обновления при запуске";
            case "Check for updates": return "Проверить обновления";
            case "Download update": return "Скачать обновление";
            case "Update requires HTTPS.": return "Для обновления требуется HTTPS.";
            case "Checking published GitHub releases…": return "Поиск опубликованных версий на GitHub…";
            case "Release information is too large.": return "Слишком большой объём сведений о версии.";
            case "No stable release is available.": return "Стабильная версия недоступна.";
            case "Release has multiple APKs. Please choose one on GitHub.": return "К версии приложено несколько APK. Выберите нужный файл на GitHub.";
            case "This release has no APK attached.": return "К этой версии не приложен APK.";
            case "Not enough free space for this update.": return "Не хватает свободного места для обновления.";
            case "APK size does not match the release.": return "Размер APK не совпадает с указанным в релизе.";
            case "APK download is incomplete.": return "Загрузка APK не завершена.";
            case "APK checksum does not match the release.": return "Контрольная сумма APK не совпадает с указанной в релизе.";
            case "Install downloaded update": return "Установить скачанное обновление";
            case "Download verified. Ready to install.": return "Файл проверен. Можно установить обновление.";
            case "APK is not a newer OpenTS-A update.": return "В этом APK нет более новой версии OpenTS-A.";
            case "APK signing certificate does not match this installation.": return "Сертификат подписи APK отличается от сертификата установленной версии.";
            case "Allow OpenTS-A updates": return "Разрешение обновлений OpenTS-A";
            case "Enable Allow from this source in Android settings, then return here to install the verified update.": return "Разрешите установку из этого источника в настройках Android. Затем вернитесь сюда, чтобы установить проверенное обновление.";
            case "Summary": return "Выберите папку или ZIP-архив с русской версией игры.";
            case "Start": return "Русские ролики, озвучка и тексты загружаются из ваших файлов. Автоматическая загрузка недоступна.";
            case "Game language: ": return "Язык игры: ";
            case "Imported ": return "Импортировано файлов: ";
            case "Reopen": return "Закройте и снова откройте OpenTS-A.";
            case "Retry import": return "Выберите источник ещё раз. Скопированные файлы сохранены.";
            case "Import stopped: ": return "Ошибка импорта: ";
            case "Save": return "Сохранить";
            case "Join": return "Войти";
            case "Send": return "Отправить";
            case "Message everyone in the lobby": return "Сообщение всем в лобби";
            case "Message everyone in the match": return "Сообщение всем в игре";
            case "Enter public room code": return "Введите код комнаты";
            case "Skirmish Player Name": return "Имя игрока";
            case "OpenTS-A room code": return "Код комнаты OpenTS-A";
            case "OpenTS-A chat report": return "Жалоба на чат OpenTS-A";
            case "No email app is available.": return "Нет почтового приложения.";
            case "Installed: ": return "Установлено: ";
            case "Available: ": return "Доступно: ";
            case "Downloading update: ": return "Загрузка обновления: ";
            case "Update stopped: ": return "Обновление остановлено: ";
            case "Could not install update: ": return "Не удалось установить обновление: ";
            case "Could not check for updates: ": return "Не удалось проверить обновления: ";
            case "Download size: ": return "Размер загрузки: ";
            case " MB. Android will ask you to confirm installation. Game files and saves are kept.": return " МБ. Подтвердите установку в Android. Файлы игры и сохранения останутся на устройстве.";
            default: return text;
        }
    }

    static String get(String code, String text) {
        if ("ru".equals(code) && text != null) return russian(text);
        int col = "de".equals(code) ? 1 : "fr".equals(code) ? 2 : "es".equals(code) ? 3 : 0;
        if (col != 0 && text != null) for (String[] row : TEXT) {
            if (text.equals(row[0])) return row[col];
            if (row[0].endsWith(" ") && text.startsWith(row[0])) return row[col] + text.substring(row[0].length()).replace("Spanish language",get(code,"Spanish language")).replace("Spanish download link",get(code,"Spanish download link"));
        }
        return text;
    }
}
