package com.opents.game;

import android.content.Context;
import java.io.*;

final class MultiplayerText {
    private final String language;

    MultiplayerText(Context context) {
        File dir = context.getExternalFilesDir(null);
        String code = null;
        if (dir != null) {
            try (BufferedReader in = new BufferedReader(new FileReader(new File(dir, ".opents-game-language")))) {
                code = in.readLine();
            } catch (IOException ignored) { }
        }
        language = code == null ? "en" : code.trim();
    }

    private String pick(String en, String de, String es, String fr) {
        switch (language) {
            case "ru": return LauncherText.get(language, en);
            case "de": return de;
            case "es": return es;
            case "fr": return fr;
            default: return en;
        }
    }

    String get(String key) {
        switch (key) {
            case "Back to game":
                return pick(key, "Zurück zum Spiel", "Volver al juego", "Retour au jeu");
            case "Save":
                return pick(key, "Speichern", "Guardar", "Enregistrer");
            case "Join":
                return pick(key, "Beitreten", "Unirse", "Rejoindre");
            case "Send":
                return pick(key, "Senden", "Enviar", "Envoyer");
            case "Cancel":
                return pick(key, "Abbrechen", "Cancelar", "Annuler");
            case "Message everyone in the lobby":
                return pick(key, "Nachricht an alle in der Lobby", "Mensaje para todos en la sala", "Message à tout le salon");
            case "Message everyone in the match":
                return pick(key, "Nachricht an alle im Spiel", "Mensaje para todos en la partida", "Message à tous les joueurs");
            case "Enter public room code":
                return pick(key, "Öffentlichen Raumcode eingeben", "Introduce el código de la sala pública", "Saisissez le code du salon public");
            case "Skirmish Player Name":
                return pick(key, "Spielername im Gefecht", "Nombre para escaramuzas", "Nom du joueur en escarmouche");
            case "OpenTS-A room code":
                return pick(key, "OpenTS-A-Raumcode", "Código de sala de OpenTS-A", "Code de salon OpenTS-A");
            case "OpenTS-A chat report":
                return pick(key, "OpenTS-A-Chatmeldung", "Denuncia de chat de OpenTS-A", "Signalement de chat OpenTS-A");
            case "No email app is available.":
                return pick(key, "Keine E-Mail-App verfügbar.", "No hay ninguna aplicación de correo disponible.", "Aucune application de messagerie disponible.");
            case "Host IP address":
                return pick(key, "IP-Adresse des Hosts", "Dirección IP del anfitrión", "Adresse IP de l’hôte");
            case "Give the public IPv4 address to the internet player. Lookup uses api.ipify.org over HTTPS. A VPN can change the address shown; this is not a port-reachability test.":
                return pick(key, "Gib dem Mitspieler deine öffentliche IPv4-Adresse. Die Abfrage erfolgt über HTTPS bei api.ipify.org. Ein VPN kann die angezeigte Adresse ändern. Die Erreichbarkeit der Ports wird nicht geprüft.", "Comparte la IPv4 pública con el otro jugador. Se consulta api.ipify.org por HTTPS. Una VPN puede cambiar la dirección mostrada. No se comprueba el acceso a los puertos.", "Communiquez votre IPv4 publique à l’autre joueur. La recherche utilise api.ipify.org via HTTPS. Un VPN peut modifier l’adresse affichée. L’accessibilité des ports n’est pas vérifiée.");
            case "Copy public IP":
                return pick(key, "Öffentliche IP kopieren", "Copiar IP pública", "Copier l’IP publique");
            case "Host IPv4":
                return pick(key, "IPv4 des Hosts", "IPv4 del anfitrión", "IPv4 de l’hôte");
            case "IP address copied":
                return pick(key, "IP-Adresse kopiert", "Dirección IP copiada", "Adresse IP copiée");
            case "Refresh addresses":
                return pick(key, "Adressen aktualisieren", "Actualizar direcciones", "Actualiser les adresses");
            case "Router setup: forward UDP 49152 and 49153 to the host phone. The guest also needs UDP 49153 forwarded. Local addresses below are for LAN/router setup, not internet joining.":
                return pick(key, "Leite UDP 49152 und 49153 zum Host-Handy weiter. Der Gast benötigt UDP 49153. Die lokalen Adressen unten dienen nur zur LAN- und Routereinrichtung.", "Redirige los puertos UDP 49152 y 49153 al móvil del anfitrión. El invitado también debe redirigir el UDP 49153. Las direcciones locales solo sirven para configurar la LAN y el router.", "Redirigez les ports UDP 49152 et 49153 vers le téléphone hôte. L’invité doit aussi rediriger le port UDP 49153. Les adresses locales ci-dessous servent uniquement à configurer le réseau local et le routeur.");
            case "Back to lobby":
                return pick(key, "Zurück zur Lobby", "Volver a la sala", "Retour au salon");
            case "Public IPv4: checking...":
                return pick(key, "Öffentliche IPv4 wird ermittelt…", "Consultando IPv4 pública…", "Recherche de l’IPv4 publique…");
            case "Local IPv4 addresses: checking...":
                return pick(key, "Lokale IPv4-Adressen werden ermittelt…", "Consultando direcciones IPv4 locales…", "Recherche des adresses IPv4 locales…");
            case "Local IPv4 addresses:\n":
                return pick(key, "Lokale IPv4-Adressen:\n", "Direcciones IPv4 locales:\n", "Adresses IPv4 locales :\n");
            case "Unavailable\n":
                return pick(key, "Nicht verfügbar\n", "No disponible\n", "Indisponible\n");
            case "Public IPv4 unavailable. Check internet access and retry, or read the WAN address in your router settings.":
                return pick(key, "Öffentliche IPv4 nicht verfügbar. Prüfe die Verbindung und versuche es erneut oder lies die WAN-Adresse im Router ab.", "IPv4 pública no disponible. Comprueba la conexión y vuelve a intentarlo o consulta la dirección WAN en el router.", "IPv4 publique indisponible. Vérifiez la connexion et réessayez ou consultez l’adresse WAN du routeur.");
            case "Public IPv4: ":
                return pick(key, "Öffentliche IPv4: ", "IPv4 pública: ", "IPv4 publique : ");
            default: return key;
        }
    }

    String help(String english) {
        return pick(english,
                "VERBINDUNGSHILFE\n" +
                "\n" +
                "Vorbereitung\n" +
                "Beide Handys benötigen dieselbe OpenTS-A-Version und passende Spieldateien. Lass das Spiel auf beiden Geräten geöffnet.\n" +
                "\n" +
                "Im selben WLAN\n" +
                "Verbinde beide Handys mit demselben WLAN. Ein Spieler erstellt im LAN-Menü eine Lobby. Der andere sucht dort nach LAN-Hosts und tritt bei. Ein Gast-WLAN kann direkte Verbindungen blockieren.\n" +
                "\n" +
                "Mobilfunk oder kein Routerzugriff\n" +
                "1. Installiert die offizielle Tailscale-App auf beiden Handys (tailscale.com).\n" +
                "2. Fügt beide Geräte über euer Konto oder eine Einladung zum selben privaten Tailscale-Netz hinzu.\n" +
                "3. Aktiviert Tailscale und bestätigt die VPN-Anfrage von Android auf beiden Geräten.\n" +
                "4. Sucht in Tailscale die IPv4-Adresse des Hosts (100.x.x.x).\n" +
                "5. Der Host erstellt eine Internet-Lobby. Der Gast tritt im Internet-Menü per IP mit der Tailscale-Adresse statt der öffentlichen IP bei.\n" +
                "Eine Portweiterleitung ist hier unnötig. Diese Methode ist ungetestet. Relais können die Verzögerung erhöhen.\n" +
                "\n" +
                "Internet über öffentliche IP\n" +
                "1. Reserviert im jeweiligen Router die lokale IP des Handys.\n" +
                "2. Leitet auf beiden Routern UDP 49153 an denselben Port des jeweiligen Handys weiter.\n" +
                "3. Leitet beim Host zusätzlich UDP 49152 an Port 49152 des Host-Handys weiter.\n" +
                "4. Der Host erstellt eine Internet-Lobby und teilt dem Gast die öffentliche IPv4 aus der Host-IP-Anzeige mit.\n" +
                "5. Der Gast tritt im Internet-Menü über diese IP bei.\n" +
                "Mobilfunkanbieter können eingehende Verbindungen sperren. Die IP-Abfrage prüft keine Ports.\n" +
                "\n" +
                "Spiel starten\n" +
                "Zurück in der Lobby wartet ihr auf die Verbindungs- und Dateiprüfung. Beide melden sich bereit, dann startet der Host das Spiel.\n" +
                "\n" +
                "Bei Problemen\n" +
                "Zeitüberschreitung – Host-Adresse, offene Lobby und ggf. gemeinsames Tailscale-Netz prüfen.\n" +
                "Spielprüfung hängt – Bei öffentlicher IP UDP 49153 auf beiden Routern prüfen.\n" +
                "Abweichende Inhalte – Gleiche Version, Karten und Spieldateien verwenden.\n" +
                "Netzwechsel – Ins Menü zurückkehren, neue Adresse prüfen und Lobby neu erstellen.\n" + "\ntailscale.com/docs/reference/faq/firewall-ports\n",
                "AYUDA DE CONEXIÓN\n" +
                "\n" +
                "Antes de empezar\n" +
                "Usad la misma versión de OpenTS-A y los mismos archivos de juego. Mantened el juego abierto en ambos móviles.\n" +
                "\n" +
                "Misma red wifi\n" +
                "Conectad los móviles a la misma red wifi. Un jugador crea una sala en el menú LAN. El otro busca anfitriones en la LAN y se une. Una red de invitados puede impedir la conexión entre dispositivos.\n" +
                "\n" +
                "Datos móviles o sin acceso al router\n" +
                "1. Instalad la aplicación oficial de Tailscale en ambos móviles (tailscale.com).\n" +
                "2. Añadid ambos a la misma red privada de Tailscale mediante vuestra cuenta o una invitación del propietario.\n" +
                "3. Activad Tailscale y aceptad la conexión VPN de Android en ambos móviles.\n" +
                "4. Buscad la dirección IPv4 del anfitrión (100.x.x.x) en Tailscale.\n" +
                "5. El anfitrión crea una sala de Internet. El invitado se une por IP desde el menú de Internet con la dirección de Tailscale en lugar de la IP pública.\n" +
                "No hace falta redirigir puertos. Esta opción aún no se ha verificado. Los repetidores pueden aumentar la latencia.\n" +
                "\n" +
                "Internet con IP pública\n" +
                "1. Reservad la IP local de cada móvil en su router.\n" +
                "2. En ambos routers, redirigid UDP 49153 al mismo puerto del móvil correspondiente.\n" +
                "3. En el router del anfitrión, redirigid también UDP 49152 al puerto 49152 de su móvil.\n" +
                "4. El anfitrión crea una sala de Internet y comparte la IPv4 pública que figura en la pantalla de IP del anfitrión.\n" +
                "5. El invitado se une por IP desde el menú de Internet con esa dirección.\n" +
                "Las redes móviles pueden bloquear conexiones entrantes. Consultar la IP no comprueba los puertos.\n" +
                "\n" +
                "Iniciar partida\n" +
                "Volved a la sala y esperad a que se comprueben la conexión y los archivos. Ambos jugadores indican que están listos y el anfitrión inicia la partida.\n" +
                "\n" +
                "Problemas de conexión\n" +
                "Tiempo agotado – Comprobad la dirección, que la sala esté abierta y, si usáis Tailscale, que estéis en la misma red privada.\n" +
                "Comprobación bloqueada – Para jugar con IP pública, revisad UDP 49153 en ambos routers.\n" +
                "Contenido distinto – Usad las mismas versiones, mapas y archivos.\n" +
                "Cambio de red – Volved al menú, comprobad la nueva dirección y cread otra sala.\n" + "\ntailscale.com/docs/reference/faq/firewall-ports\n",
                "AIDE À LA CONNEXION\n" +
                "\n" +
                "Avant de commencer\n" +
                "Utilisez la même version d’OpenTS-A et les mêmes fichiers de jeu. Gardez le jeu ouvert sur les deux téléphones.\n" +
                "\n" +
                "Même réseau Wi-Fi\n" +
                "Connectez les téléphones au même Wi-Fi. Un joueur crée un salon dans le menu LAN. L’autre recherche les hôtes du réseau local et rejoint la partie. Un réseau invité peut bloquer les connexions entre appareils.\n" +
                "\n" +
                "Données mobiles ou routeur inaccessible\n" +
                "1. Installez l’application officielle Tailscale sur les deux téléphones (tailscale.com).\n" +
                "2. Ajoutez les deux appareils au même réseau privé Tailscale via votre compte ou une invitation du propriétaire.\n" +
                "3. Activez Tailscale et acceptez la connexion VPN d’Android sur les deux téléphones.\n" +
                "4. Repérez dans Tailscale l’IPv4 de l’hôte (100.x.x.x).\n" +
                "5. L’hôte crée un salon Internet. L’invité rejoint la partie par IP dans le menu Internet avec l’adresse Tailscale au lieu de l’IP publique.\n" +
                "Aucune redirection de port nécessaire. Cette méthode reste à vérifier. Les relais peuvent augmenter la latence.\n" +
                "\n" +
                "Internet par IP publique\n" +
                "1. Réservez l’IP locale de chaque téléphone sur son routeur.\n" +
                "2. Sur les deux routeurs, redirigez le port UDP 49153 vers le même port du téléphone correspondant.\n" +
                "3. Chez l’hôte, redirigez aussi le port UDP 49152 vers le port 49152 du téléphone hôte.\n" +
                "4. L’hôte crée un salon Internet et communique l’IPv4 publique affichée dans le menu IP de l’hôte.\n" +
                "5. L’invité rejoint la partie par IP dans le menu Internet avec cette adresse.\n" +
                "Les opérateurs mobiles peuvent bloquer les connexions entrantes. La recherche d’IP ne vérifie pas les ports.\n" +
                "\n" +
                "Lancer la partie\n" +
                "Revenez au salon et attendez la vérification de la connexion et des fichiers. Les deux joueurs se déclarent prêts, puis l’hôte lance la partie.\n" +
                "\n" +
                "Dépannage\n" +
                "Délai dépassé – Vérifiez l’adresse, l’ouverture du salon et, avec Tailscale, l’appartenance au même réseau privé.\n" +
                "Vérification bloquée – Avec une IP publique, vérifiez UDP 49153 sur les deux routeurs.\n" +
                "Contenu différent – Utilisez les mêmes versions, cartes et fichiers.\n" +
                "Changement de réseau – Revenez au menu, vérifiez la nouvelle adresse et recréez le salon.\n" + "\ntailscale.com/docs/reference/faq/firewall-ports\n");
    }
}
