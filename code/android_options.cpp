#include <fstream>
#include "always.h"
#ifdef __ANDROID__
#include "route_toolbar.h"
#endif
#include "tactical_controls.h"
#include <cstdlib>

#ifdef __ANDROID__
#include "android_options.h"
#include "android_objectives.h"
#include "android_support.h"
#include "android_controls.h"
#include "android_lan.h"
#include "android_lan_game.h"
#include "android_relay_socket.h"
#include <future>
#include <thread>
#include "_rules.h"
#include "rules.h"
#include <chrono>
#include <functional>
#include <random>
#include "newmenu.h"
#include "grphmenu.h"
#include "campaign.h"
#include "chat.h"
#include "addon.h"
#include "enviro.h"
#include "init.h"
#include "netshare.h"
#include "mapgen.h"
#include "houstype.h"
#include "movie.h"
#include "movies.h"
#include "mainloop.h"
#include "android_video.h"
#include "_keyboar.h"
#include "_map.h"
#include "_surface.h"
#include "_command.h"
#include "_tooltip.h"
#include "cctooltip.h"
#include "ccini.h"
#include "ccfile.h"
#include "command.h"
#include "conquer.h"
#include "dialog.h"
#include "dsurface.h"
#include "gamedirs.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "index.h"
#include "language/language.h"
#include "queue.h"
#include "savemgr.h"
#include "saveload.h"
#include "savever.h"
#include "scenario.h"
#include "session.h"
#include "textbtn.h"
#include "srfcache.h"
#include "ownrdraw.h"
#include "font.h"
#include "scheme.h"
#include "convert.h"
#include "palette.h"
#include "preview.h"
#include "rgb.h"
#include "techno.h"
#include "theme.h"
#include "utf8.h"
#include "audio/audioengine.h"
#include <algorithm>
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

extern char const * Android_Fetch_String(int id);
extern char const * Android_Menu_String(char const * text);
extern bool Android_German_Game(void);
extern bool Android_Spanish_Game(void);
extern bool Android_French_Game(void);

static char const * Data_Basename(char const * path)
{
	char const * basename = path;
	for (char const * character = path; *character; ++character) {
		if (*character == '/' || *character == '\\') basename = character + 1;
	}
	return basename;
}

char const * Android_Mission_Text_Section(CCINIClass const & ini, char const * scenario)
{
	if (!Android_Russian_Game() || ini.Is_Present(scenario)) return scenario;
	char const * basename = Data_Basename(scenario);
	return *basename && ini.Is_Present(basename) ? basename : scenario;
}

namespace {

struct MenuTranslation {
    char const * en;
    char const * de;
    char const * es;
    char const * fr;
    char const * caption() const {
        if (Android_Spanish_Game()) return es;
        if (Android_French_Game()) return fr;
        return Android_German_Game() ? de : en;
    }
};

bool Has_Menu_Translations()
{
    return Android_German_Game() || Android_Spanish_Game() || Android_French_Game();
}

std::string Localized_Menu_Value(std::string value)
{
    static constexpr MenuTranslation values[] = {
        {"Largest", "Sehr groß", "Máximo", "Maximal"},
        {"Compact", "Kompakt", "Compacto", "Compact"},
        {"Comfortable", "Mittel", "Cómodo", "Confort"},
        {"Wide", "Breit", "Amplio", "Large"},
        {"Hidden", "Ausgeblendet", "Oculto", "Masqué"},
        {"Bottom", "Unten", "Abajo", "En bas"},
        {"Top", "Oben", "Arriba", "En haut"},
        {"Split", "Geteilt", "Dividido", "Séparé"},
        {"On", "An", "Sí", "Oui"},
        {"Off", "Aus", "No", "Non"},
        {"Easy", "Leicht", "Fácil", "Facile"},
        {"Hard", "Schwer", "Difícil", "Difficile"},
        {"Random Map", "Zufallskarte", "Mapa aleatorio", "Carte aléatoire"},
        {"Temperate", "Gemäßigt", "Templado", "Tempéré"},
        {"Desert", "Wüste", "Desierto", "Désert"},
        {"Mutated", "Mutiert", "Mutado", "Muté"},
        {"Morning", "Morgen", "Mañana", "Matin"},
        {"Afternoon", "Nachmittag", "Tarde", "Après-midi"},
        {"Dusk", "Dämmerung", "Anochecer", "Crépuscule"},
        {"Night", "Nacht", "Noche", "Nuit"},
        {"Small", "Klein", "Pequeño", "Petit"},
        {"Medium", "Mittel", "Mediano", "Moyen"},
        {"Large", "Groß", "Grande", "Grand"},
        {"Very Large", "Sehr groß", "Muy grande", "Très grand"},
        {"Red", "Rot", "Rojo", "Rouge"},
        {"Blue", "Blau", "Azul", "Bleu"},
        {"Green", "Grün", "Verde", "Vert"},
        {"Purple", "Lila", "Morado", "Violet"},
        {"Pink", "Rosa", "Rosa", "Rose"},
        {"Gold", "Gold", "Dorado", "Or"},
        {"Orange", "Orange", "Naranja", "Orange"},
        {"Cyan", "Cyan", "Cian", "Cyan"},
        {"Taiga", "Taiga", "Taiga", "Taïga"},
        {"Tundra", "Tundra", "Tundra", "Toundra"}
    };
    for (auto const & item : values) if (value == item.en) { value = item.caption(); break; }
    return value;
}

// Keep translated labels separate from stored names, map identifiers and option values.
std::string Lobby_Text(std::string const & text)
{
    if (!Has_Menu_Translations()) return text;
    static constexpr MenuTranslation entries[] = {
        {"Back", "Zurück", "Volver", "Retour"},
        {"Confirm", "Bestätigen", "Confirmar", "Confirmer"},
        {"Clear", "Leeren", "Borrar", "Effacer"},
        {"Name Your Save", "Spielstand benennen", "Nombre de partida", "Nom de la sauvegarde"},
        {"Restate Briefing", "Auftrag anzeigen", "Ver instrucciones", "Revoir les objectifs"},
        {"LAN match", "LAN-Spiel", "Partida LAN", "Partie en réseau"},
        {"Previous", "Zurück", "Anterior", "Précédent"},
        {"Next", "Weiter", "Siguiente", "Suivant"},
        {"Paste the code copied by the host.", "Code des Hosts einfügen.", "Pega el código del anfitrión.", "Collez le code de l'hôte."},
        {"Report Chat", "Chat melden", "Denunciar chat", "Signaler le chat"},
        {"Report one message with the last 10 for context.", "Meldung mit den letzten 10 Nachrichten.", "Se adjuntan los últimos 10 mensajes.", "Les 10 derniers messages seront joints."},
        {"Review Chat Report", "Meldung prüfen", "Revisar denuncia", "Vérifier le signalement"},
        {"Open Email Draft", "E-Mail öffnen", "Abrir correo", "Ouvrir le mail"},
        {"Lobby chat is muted.", "Lobby-Chat stumm.", "Chat de sala silenciado.", "Chat du salon désactivé."},
        {"No messages yet.", "Noch keine Nachrichten.", "No hay mensajes.", "Aucun message."},
        {"Lobby Chat", "Lobby-Chat", "Chat de sala", "Chat du salon"},
        {"Write", "Schreiben", "Escribir", "Écrire"},
        {"Unmute", "Ton an", "Activar", "Activer"},
        {"Mute", "Stumm", "Silenciar", "Couper"},
        {"Report", "Melden", "Denunciar", "Signaler"},
        {"Message everyone in the lobby", "An alle in der Lobby", "Mensaje a toda la sala", "Message à tout le salon"},
        {"Message everyone in the match", "An alle im Spiel", "Mensaje a todos en la partida", "Message à tous les joueurs"},
        {"Match Chat", "Spielchat", "Chat de partida", "Chat de partie"},
        {"Write Message", "Nachricht schreiben", "Escribir mensaje", "Écrire un message"},
        {"Unmute Chat", "Chat aktivieren", "Activar chat", "Activer le chat"},
        {"Mute Chat", "Chat stummschalten", "Silenciar chat", "Couper le chat"},
        {"Public Rooms", "Offene Räume", "Salas públicas", "Salons publics"},
        {"Loading public rooms...", "Suche offene Räume...", "Buscando salas públicas...", "Recherche de salons publics..."},
        {"Refresh", "Neu laden", "Actualizar", "Actualiser"},
        {"Enter Room Code", "Code eingeben", "Introducir código", "Entrer le code"},
        {"No compatible rooms with open seats.", "Kein passender Raum mit freiem Platz.", "No hay salas compatibles con plazas.", "Aucun salon compatible avec place libre."},
        {"Select a room to join.", "Raum zum Beitreten wählen.", "Elige una sala para unirte.", "Choisissez un salon à rejoindre."},
        {"Enter public room code", "Raumcode eingeben", "Introduce el código de sala", "Entrez le code du salon"},
        {"Room Code", "Raumcode", "Código de sala", "Code du salon"},
        {"Paste the 32-character code copied by the host.", "32 Zeichen langen Host-Code einfügen.", "Pega el código de 32 caracteres del host.", "Collez le code de 32 caractères de l'hôte."},
        {"Spectator", "Zuschauer", "Espectador", "Spectateur"},
        {"None", "Ohne", "Ninguno", "Aucune"},
        {"Public Profile", "Öffentliches Profil", "Perfil público", "Profil public"},
        {"Please wait", "Bitte warten", "Espera", "Patientez"},
        {"Contacting the profile service...", "Verbinde mit Profildienst...", "Conectando al servicio de perfiles...", "Connexion au service de profils..."},
        {"Create Profile", "Profil erstellen", "Crear perfil", "Créer un profil"},
        {"Edit Name", "Name ändern", "Editar nombre", "Modifier le nom"},
        {"Delete", "Löschen", "Borrar", "Effacer"},
        {"Space", "Leertaste", "Espacio", "Espace"},
        {"All Units", "Alle Einheiten", "Todas las unidades", "Toutes les unités"},
        {"Scatter", "Zerstreuen", "Dispersar", "Disperser"},
        {"Save", "Speichern", "Guardar", "Sauver"},
        {"Profile Name", "Profilname", "Nombre del perfil", "Nom du profil"},
        {"Choose a public display name", "Öffentlichen Namen wählen", "Elige un nombre público", "Choisissez un nom public"},
        {"Player Stats", "Spielerstatistik", "Estadísticas", "Statistiques"},
        {"Short Game", "Kurzes Spiel", "Partida corta", "Partie courte"},
        {"Crates", "Kisten", "Cajas", "Caisses"},
        {"Fog of War", "Kriegsnebel", "Niebla de guerra", "Brouillard"},
        {"Breakable Bridges", "Brücken zerstörbar", "Puentes frágiles", "Ponts fragiles"},
        {"MCV Redeploy", "MBF mobil", "Reubicar VCM", "Redéployer VCM"},
        {"Multi Engineer", "Mehrere Ing.", "Varios ingenieros", "Ing. multiples"},
        {"Build off Allies", "Bei Verb. bauen", "Construir junto a aliados", "Bâtir chez alliés"},
        {"In-match Alliances", "Allianzen im Spiel", "Alianzas en juego", "Alliances en jeu"},
        {"Harvester Immunity", "Sammlerschutz", "Cosech. inmunes", "Collect. protégés"},
        {"Starting Bases", "Startbasen", "Bases iniciales", "Bases de départ"},
        {"No Engineer Attacks", "Kein Ing.-Angriff", "Sin ataque de ing.", "Pas d'attaque ing."},
        {"No Harv. Scouting", "Kein Sammler-Scout", "Sin explorar cosech.", "Pas d'écl. collect."},
        {"No Harv. Bombing", "Sammler nicht bomb.", "Sin bomb. cosech.", "Pas de bomb. coll."},
        {"No Superweapons", "Keine Superwaffen", "Sin superarmas", "Sans superarmes"},
        {"1 Factory per Type", "1 Fabrik je Typ", "1 fábrica por tipo", "1 usine par type"},
        {"Remake on Desync", "Neu bei Desync", "Repetir si desinc.", "Rejouer si désync."},
        {"Quit = Forfeit", "Ende = Aufgabe", "Salir = rendirse", "Quitter = forfait"},
        {"Swap Starts", "Start tauschen", "Cambiar inicio", "Échanger départs"},
        {"No Coaching", "Keine Tipps", "Sin consejos", "Sans conseils"},
        {"No Build Past Mid", "Bau bis Mitte", "Hasta el centro", "Bâtir sur sa moitié"},
        {"No Rush", "Waffenruhe", "Tregua", "Trêve"},
        {"Starting Credits", "Startkapital", "Créditos iniciales", "Crédits initiaux"},
        {"Starting Units", "Starteinheiten", "Unidades iniciales", "Unités initiales"},
        {"Starting Speed", "Starttempo", "Velocidad inicial", "Vitesse initiale"},
        {"Tech Level", "Techstufe", "Nivel técnico", "Niveau tech."},
        {"Game Settings", "Spieloptionen", "Ajustes", "Paramètres"},
        {"House Rules", "Hausregeln", "Reglas propias", "Règles maison"},
        {"Reset Defaults", "Standard", "Restablecer", "Par défaut"},
        {"Game Rules", "Regeln", "Reglas", "Règles"},
        {"Players enforce these agreements.", "Spieler achten selbst auf diese Regeln.", "Los jugadores aplican estas reglas.", "Les joueurs font respecter ces règles."},
        {"Tap Ready to accept both sets of rules.", "Bereit bestätigt beide Regelwerke.", "Listo acepta ambos grupos de reglas.", "Prêt valide les deux jeux de règles."},
        {"Changes clear everyone's Ready status.", "Änderungen lösen Bereit-Status aller.", "Los cambios anulan todos los Listo.", "Tout changement annule les validations."},
        {"Review the rules before tapping Ready.", "Vor Bereit bitte Regeln prüfen.", "Revisa las reglas antes de pulsar Listo.", "Vérifiez les règles avant de valider."},
        {"Starting units exclude the MCV.", "Starteinheiten ohne MBF.", "El VCM no cuenta como unidad inicial.", "Le VCM est exclu des unités initiales."},
        {"Local Wi-Fi", "Lokales WLAN", "Wi-Fi local", "Wi-Fi local"},
        {"No installed multiplayer maps or sides.", "Keine Karten oder Parteien installiert.", "Faltan mapas o facciones multijugador.", "Cartes ou factions multijoueur absentes."},
        {"Host Lobby", "Lobby erstellen", "Crear sala", "Créer un salon"},
        {"Join by IP", "Über IP beitreten", "Unirse por IP", "Rejoindre par IP"},
        {"Find LAN Hosts", "LAN-Spiele suchen", "Buscar partidas LAN", "Chercher des parties LAN"},
        {"Browse Public Rooms", "Offene Räume suchen", "Buscar salas públicas", "Voir les salons publics"},
        {"My Profile", "Mein Profil", "Mi perfil", "Mon profil"},
        {"Connection Help", "Netzhilfe", "Ayuda de red", "Aide réseau"},
        {"Internet Multiplayer", "Internetspiel", "Multijugador en línea", "Multijoueur en ligne"},
        {"Public rooms use the relay. No port forwarding needed.", "Offene Räume nutzen ein Relay ohne Portfreigabe.", "Salas públicas con relé, sin abrir puertos.", "Relais public sans redirection de port."},
        {"Join by IP requires direct network access.", "IP-Beitritt braucht direkten Zugang.", "Por IP se necesita acceso directo.", "Par IP, un accès direct est requis."},
        {"Use matching builds and game data.", "Gleiche Version und Spieldaten nutzen.", "Usa la misma versión y datos de juego.", "Même version et mêmes données requises."},
        {"LAN Match", "LAN-Spiel", "Partida LAN", "Partie LAN"},
        {"Everyone needs this build and the same Wi-Fi.", "Gleiche Version und gleiches WLAN nötig.", "Misma versión y red Wi-Fi para todos.", "Même version et même Wi-Fi requis."},
        {"Up to eight players, depending on the map.", "Je nach Karte bis zu acht Spieler.", "Hasta ocho jugadores según el mapa.", "Jusqu'à huit joueurs selon la carte."},
        {"Could not open help.", "Hilfe nicht verfügbar.", "No se pudo abrir la ayuda.", "Aide indisponible."},
        {"Lobby Visibility", "Sichtbarkeit", "Visibilidad de sala", "Visibilité du salon"},
        {"Public", "Öffentlich", "Pública", "Public"},
        {"Private", "Privat", "Privada", "Privé"},
        {"Public rooms show the lobby name, map and player count.", "Öffentlich sichtbar: Name, Karte, Anzahl.", "Se verán nombre, mapa y nº de jugadores.", "Nom, carte et nombre de joueurs visibles."},
        {"Connecting to game relay...", "Verbinde mit Relay...", "Conectando al relé...", "Connexion au relais..."},
        {"Could not open the game relay.", "Relay nicht erreichbar.", "Relé no disponible.", "Relais indisponible."},
        {"This room returned an invalid address.", "Ungültige Raumadresse.", "Dirección de sala no válida.", "Adresse du salon invalide."},
        {"Connect", "Verbinden", "Conectar", "Connexion"},
        {"Host IPv4 address", "IPv4-Adresse des Hosts", "IPv4 del anfitrión", "IPv4 de l'hôte"},
        {"Enter the host's public IPv4 address", "Öffentliche Host-IPv4 eingeben", "Introduce la IPv4 pública del anfitrión", "Entrez l'IPv4 publique de l'hôte"},
        {"Invalid address", "Ungültige Adresse", "Dirección no válida", "Adresse invalide"},
        {"Enter four numbers from 0 to 255, separated by dots.", "Vier Zahlen (0-255) mit Punkten trennen.", "Cuatro números (0-255) con puntos.", "Quatre nombres (0-255) avec des points."},
        {"Guest", "Gast", "Invitado", "Invité"},
        {"Public room listed.", "Raum veröffentlicht.", "Sala publicada.", "Salon publié."},
        {"LAN launch failed", "LAN-Start fehlgeschlagen", "Error al iniciar partida LAN", "Échec du lancement LAN"},
        {"Could not prepare the selected match.", "Spielvorbereitung fehlgeschlagen.", "No se pudo preparar la partida.", "Préparation de la partie impossible."},
        {"Spectators have no starting position.", "Zuschauer haben keinen Startplatz.", "Los espectadores no tienen posición.", "Les spectateurs n'ont pas de position."},
        {"Choose a free position or leave it on Auto.", "Freien Platz wählen oder Auto lassen.", "Elige una posición libre o deja Auto.", "Choisissez une place libre ou Auto."},
        {"Auto (Selected)", "Auto (gewählt)", "Auto (elegido)", "Auto (choisi)"},
        {"Choose a saved profile or play as a guest.", "Profil wählen oder als Gast spielen.", "Elige un perfil o juega como invitado.", "Choisissez un profil ou jouez en invité."},
        {"Cannot open gameplay port. Back and retry.", "Spielport blockiert. Erneut versuchen.", "Puerto bloqueado. Vuelve a intentarlo.", "Port bloqué. Revenez et réessayez."},
        {"Checking gameplay connection...", "Prüfe Verbindung...", "Comprobando conexión...", "Vérification de la connexion..."},
        {"Check map files, sides and starting positions.", "Karte, Parteien und Startplätze prüfen.", "Revisa mapa, facciones y posiciones.", "Vérifiez carte, factions et positions."},
        {"Game data differs. Use the same map and rules.", "Andere Daten. Karte und Regeln prüfen.", "Datos distintos. Revisa mapa y reglas.", "Données différentes. Vérifiez les règles."},
        {"Waiting for players to check their game data.", "Warte auf Datenprüfung der Spieler.", "Esperando verificación de los jugadores.", "Attente de la vérification des données."},
        {"Two players chose the same colour. Pick another.", "Farbe belegt. Andere wählen.", "Color repetido. Elige otro.", "Couleur prise. Choisissez-en une autre."},
        {"Choose a larger map or change who spectates.", "Größere Karte oder mehr Zuschauer nötig.", "Elige otro mapa o más espectadores.", "Carte trop petite. Ajoutez des spectateurs."},
        {"Two players picked the same start. Pick another.", "Startplatz belegt. Anderen wählen.", "Posición ocupada. Elige otra.", "Position prise. Choisissez-en une autre."},
        {"Starting match - waiting for peer...", "Spielstart - warte auf Mitspieler...", "Inicio - esperando al otro jugador...", "Début - attente des joueurs..."},
        {"Everyone is ready. Host can start.", "Alle bereit. Host kann starten.", "Todos listos. El anfitrión puede iniciar.", "Tous prêts. L'hôte peut lancer."},
        {"Tap Ready when your setup is confirmed.", "Nach der Prüfung Bereit drücken.", "Pulsa Listo tras la comprobación.", "Après vérification, appuyez sur Prêt."},
        {"Waiting for lobby confirmation.", "Warte auf Lobby-Bestätigung.", "Esperando confirmación de sala.", "Attente de confirmation du salon."},
        {"Copy Code", "Code", "Copiar", "Copier"},
        {"Host IP", "Host-IP", "IP host", "IP hôte"},
        {"Chat (New)", "Chat neu", "Chat +", "Chat +"},
        {"Map Preview", "Vorschau", "Vista previa", "Aperçu"},
        {"Connecting", "Verbinde", "Conectando", "Connexion"},
        {"Profile", "Profil", "Perfil", "Profil"},
        {"Side: Shared Nod", "Fraktion: Nod (koop.)", "Bando: Nod coop.", "Camp: Nod coop."},
        {"Side: Shared GDI", "Fraktion: GDI (koop.)", "Bando: GDI coop.", "Camp: GDI coop."},
        {"Side", "Fraktion", "Bando", "Camp"},
        {"Team", "Team", "Equipo", "Équipe"},
        {"Colour", "Farbe", "Color", "Couleur"},
        {"Map", "Karte", "Mapa", "Carte"},
        {"Multiplayer Modes", "Spielmodi", "Modos de juego", "Modes de jeu"},
        {"Not Ready", "Nicht bereit", "No listo", "Pas prêt"},
        {"Ready", "Bereit", "Listo", "Prêt"},
        {"Start Game", "Spiel starten", "Iniciar partida", "Lancer"},
        {"Starting Positions", "Startplätze", "Posiciones iniciales", "Positions de départ"},
        {"Choose Profile", "Profil wählen", "Elegir perfil", "Choisir un profil"},
        {"Internet Lobby", "Internet-Lobby", "Sala en línea", "Salon en ligne"},
        {"Room code copied.", "Raumcode kopiert.", "Código copiado.", "Code copié."},
        {"Could not open address details.", "Adressdetails nicht verfügbar.", "Dirección no disponible.", "Adresse indisponible."},
        {"Classic VS", "Klassisch VS", "VS clásico", "VS classique"},
        {"Current mode: Co-Commander", "Modus: Co-Commander", "Modo: Co-Commander", "Mode: Co-Commander"},
        {"Current mode: Classic VS", "Modus: Klassisch VS", "Modo: VS clásico", "Mode: VS classique"},
        {"Co-Commander: campaign missions for 2-4 players.", "Co-Commander: Kampagne für 2-4 Spieler.", "Co-Commander: campaña de 2 a 4 jugadores.", "Co-Commander: campagne à 2-4 joueurs."},
        {"The host chooses the mode.", "Der Host wählt den Modus.", "El anfitrión elige el modo.", "L'hôte choisit le mode."},
        {"Co-Commander supports up to four players without spectators.", "Max. 4 Spieler, keine Zuschauer.", "Máx. 4 jugadores, sin espectadores.", "4 joueurs max., sans spectateurs."},
        {"Select Campaign", "Kampagne wählen", "Elegir campaña", "Choisir la campagne"},
        {"Select Multiplayer Map", "Mehrspielerkarte wählen", "Elegir mapa multijugador", "Choisir la carte multijoueur"},
        {"Mission accomplished", "Mission erfüllt", "Misión cumplida", "Mission accomplie"},
        {"Mission failed", "Mission gescheitert", "Misión fallida", "Échec de la mission"},
        {"Continue", "Weiter", "Continuar", "Continuer"},
        {"Choose the next mission", "Nächste Mission wählen", "Elegir la siguiente misión", "Choisir la mission suivante"},
        {"Next campaign mission", "Nächste Mission", "Siguiente misión", "Mission suivante"},
        {"Return to menu", "Zum Menü", "Volver al menú", "Retour au menu"},
        {"Waiting for all commanders to continue.", "Warte auf alle Kommandeure.", "Esperando a los comandantes.", "Attente des commandants."},
        {"LAN transport is unavailable.", "LAN nicht verfügbar.", "LAN no disponible.", "LAN indisponible."},
        {"Cannot open LAN socket.", "LAN-Socket nicht verfügbar.", "No se pudo abrir el socket LAN.", "Socket LAN indisponible."},
        {"Waiting for a player...", "Warte auf Spieler...", "Esperando jugador...", "Attente d'un joueur..."},
        {"Searching local Wi-Fi...", "Suche im WLAN...", "Buscando en Wi-Fi...", "Recherche en Wi-Fi..."},
        {"Enter the host IPv4 address.", "Host-IPv4 eingeben.", "Introduce la IPv4 del anfitrión.", "Entrez l'IPv4 de l'hôte."},
        {"Lobby open", "Lobby offen", "Sala abierta", "Salon ouvert"},
        {"A player disconnected.", "Spieler getrennt.", "Un jugador se desconectó.", "Un joueur s'est déconnecté."},
        {"Player disconnected. Waiting...", "Spieler getrennt. Warte...", "Jugador desconectado. Esperando...", "Joueur déconnecté. Attente..."},
        {"Connection timed out. Searching...", "Zeit abgelaufen. Suche...", "Tiempo agotado. Buscando...", "Délai dépassé. Recherche..."},
        {"Timed out. Back and check IP / port forwarding.", "Zeit abgelaufen. IP und Ports prüfen.", "Tiempo agotado. Revisa IP y puertos.", "Délai dépassé. Vérifiez IP et ports."},
        {"Start ", "Start ", "Inicio ", "Départ "},
        {" (You)", " (Du)", " (Tú)", " (Vous)"},
        {" (Team ", " (Team ", " (Equipo ", " (Équipe "},
        {" (Taken)", " (Belegt)", " (Ocupado)", " (Pris)"},
        {" playing, ", " Spieler, ", " jugando, ", " joueurs, "},
        {" watching", " Zuschauer", " mirando", " spectateurs"},
        {"Waiting for ", "Nicht bereit: ", "Falta confirmar: ", "En attente de "},
        {" to ready up.", ".", ".", "."},
        {"Up to ", "Bis zu ", "Hasta ", "Jusqu'à "},
        {" players on this map.", " Spieler auf dieser Karte.", " jugadores en este mapa.", " joueurs sur cette carte."},
        {" (Watch)", " (Zusch.)", " (Obs.)", " (Obs.)"},
        {"Join ", "Beitreten ", "Unirse ", "Rejoindre "},
        {"Page ", "Seite ", "Página ", "Page "},
        {" of ", " von ", " de ", " sur "},
        {"Credits remaining  ", "Restkapital  ", "Créditos restantes  ", "Crédits restants  "},
        {"Allied losses  ", "Verbündet  ", "Bajas aliadas  ", "Pertes alliées  "},
        {"Enemy losses  ", "Feind  ", "Bajas enemigas  ", "Pertes ennemies  "},
        {" units, ", " Einh., ", " uds., ", " unités, "},
        {" structures", " Gebäude", " estructuras", " bâtiments"},
        {"Mission time  ", "Spielzeit  ", "Duración  ", "Durée  "},
        {"Connecting to ", "Verbinde mit ", "Conectando a ", "Connexion à "},
        {"Connected", "Verbunden", "Conectado", "Connecté"},
    };
    for (auto const & entry : entries) if (text == entry.en) return entry.caption();
    if (text.rfind("Connecting to ", 0) == 0) return Lobby_Text("Connecting to ") + text.substr(14);
    auto const split = text.find(": ");
    if (split == std::string::npos) return text;
    auto const key = text.substr(0, split);
    for (auto const & entry : entries) {
        if (key != entry.en) continue;
        auto value = text.substr(split + 2);
        if (key == "Team" && (value == "None" || value == "Spectator")) value = Lobby_Text(value);
        else if (key == "Colour" || value == "On" || value == "Off") {
            if (key != "Profile" && key != "Map") value = Localized_Menu_Value(value);
        }
        return std::string(entry.caption()) + ": " + value;
    }
    return text;
}

std::string Localized_Menu_Label(std::string const & text)
{
    static constexpr MenuTranslation labels[] = {
        {"About OpenTS-A", "Über OpenTS-A", "Acerca de OpenTS-A", "À propos d'OpenTS-A"},
        {"Support Development", "Entwicklung unterstützen", "Apoyar el desarrollo", "Soutenir le développement"},
        {"Support OpenTS-A", "OpenTS-A unterstützen", "Apoyar OpenTS-A", "Soutenir OpenTS-A"},
        {"OpenTS Project", "OpenTS-Projekt", "Proyecto OpenTS", "Projet OpenTS"},
        {"Android port by GEARS0FUMP45.", "Android-Portierung von GEARS0FUMP45.", "Versión Android de GEARS0FUMP45.", "Portage Android par GEARS0FUMP45."},
        {"Based on OpenTS by the OpenTS developers.", "Basiert auf OpenTS vom OpenTS-Team.", "Basado en OpenTS, del equipo de OpenTS.", "Basé sur OpenTS, par l'équipe OpenTS."},
        {"Tiberian Sun was created by Westwood Studios", "Tiberian Sun stammt von Westwood Studios", "Westwood Studios creó Tiberian Sun", "Westwood Studios a créé Tiberian Sun"},
        {"and published by Electronic Arts.", "und erschien bei Electronic Arts.", "y Electronic Arts lo publicó.", "et Electronic Arts l'a publié."},
        {"Unofficial; not affiliated with Electronic Arts.", "Inoffiziell und unabhängig von Electronic Arts.", "No oficial. Sin relación con Electronic Arts.", "Non officiel, sans lien avec Electronic Arts."},
        {"Support development by GEARS0FUMP45.", "Unterstütze die Arbeit von GEARS0FUMP45.", "Apoya el trabajo de GEARS0FUMP45.", "Soutenez le travail de GEARS0FUMP45."},
        {"Donations are optional. All features stay free.", "Spenden sind freiwillig. Alles bleibt kostenlos.", "Donar es opcional. Todo sigue siendo gratis.", "Dons facultatifs. Tout reste gratuit."},
        {"Support does not purchase game files or content.", "Spenden kaufen keine Spielinhalte.", "Los donativos no compran contenido.", "Les dons n'achètent aucun contenu."},
        {"Links open in your browser.", "Links öffnen sich im Browser.", "Los enlaces se abren en el navegador.", "Les liens s'ouvrent dans le navigateur."},
        {"Touch Controls", "Touchsteuerung", "Controles táctiles", "Commandes tactiles"},
        {"Display", "Anzeige", "Pantalla", "Affichage"},
        {"Check for updates", "Updates suchen", "Buscar actualizaciones", "Vérifier les mises à jour"},
        {"Tactical Buttons / Help", "Taktikschaltflächen / Hilfe", "Botones tácticos / Ayuda", "Boutons tactiques / Aide"},
        {"Tactical Controls", "Taktiksteuerung", "Controles tácticos", "Commandes tactiques"},
        {"Tactical Buttons", "Taktikschaltflächen", "Botones tácticos", "Boutons tactiques"},
        {"Controls Guide", "Steuerungshilfe", "Guía de controles", "Guide des commandes"},
        {"Control Schemes", "Steuerungsarten", "Tipos de control", "Modes de commande"},
        {"Modern Touch", "Moderne Touchsteuerung", "Táctil moderno", "Tactile moderne"},
        {"Modern Touch (active)", "Moderne Touchsteuerung (aktiv)", "Táctil moderno (activo)", "Tactile moderne (actif)"},
        {"Original Touch (disabled)", "Originalsteuerung (deaktiviert)", "Táctil original (desactivado)", "Tactile initial (désactivé)"},
        {"Classic Cursor - coming later", "Klassischer Mauszeiger (geplant)", "Cursor clásico (próximamente)", "Curseur classique (à venir)"},
        {"Advanced Touch - coming later", "Erweiterte Touchsteuerung (geplant)", "Táctil avanzado (próximamente)", "Tactile avancé (à venir)"},
        {"Modern Touch is the only enabled scheme.", "Nur die moderne Touchsteuerung ist aktiv.", "Solo está activo el modo táctil moderno.", "Seul le mode tactile moderne est actif."},
        {"Mouse + Keyboard", "Maus und Tastatur", "Ratón y teclado", "Souris et clavier"},
        {"Shortcuts and Placement", "Schnelltasten und Platzierung", "Atajos y colocación", "Raccourcis et placement"},
        {"Choose a control scheme to see how it works.", "Steuerungsart für die Anleitung wählen.", "Elige un control para ver cómo funciona.", "Choisissez un mode pour voir son guide."},
        {"Customize Shortcuts", "Tasten anpassen", "Personalizar atajos", "Modifier les raccourcis"},
        {"Controller + Touch", "Controller und Touch", "Mando y táctil", "Manette et tactile"},
        {"Reset Controls", "Zurücksetzen", "Restablecer controles", "Réinitialiser"},
        {"Scheme: Modern Touch", "Steuerung: Modern", "Control: Táctil moderno", "Mode : tactile moderne"},
        {"Scheme: Original Touch", "Steuerung: Original", "Control: Táctil original", "Mode : tactile initial"},
        {"Tap unit: Select", "Einheit antippen: auswählen", "Toca una unidad para seleccionarla.", "Touchez une unité pour la sélectionner."},
        {"Tap ground: Move (after tap interval)", "Boden antippen: nach kurzer Pause bewegen", "Toca el suelo para mover tras una pausa.", "Touchez le sol : déplacement après délai."},
        {"Tap enemy: Attack", "Gegner antippen: angreifen", "Toca un enemigo para atacar.", "Touchez un ennemi pour attaquer."},
        {"Hold + drag: Pan camera", "Halten und ziehen: Kamera bewegen", "Mantén y arrastra para mover la cámara.", "Appui long et glisser : déplacer la vue."},
        {"Drag, then release: Box-select units", "Ziehen und loslassen: Auswahlrahmen", "Arrastra y suelta para seleccionar.", "Glisser puis relâcher : sélection de zone."},
        {"Double-tap unit: Select same type", "Doppeltipp: gleichen Einheitentyp wählen", "Doble toque: unidades del mismo tipo.", "Double appui : unités du même type."},
        {"Second tap + drag: Box-select units", "Beim zweiten Tippen ziehen: Auswahlrahmen", "Arrastra al segundo toque para seleccionar.", "Glisser au 2e appui : sélection de zone."},
        {"Second tap + drag: Pan camera", "Beim zweiten Tippen ziehen: Kamera bewegen", "Arrastra al segundo toque para mover la vista.", "Glisser au 2e appui : déplacer la vue."},
        {"Pinch: Zoom battlefield", "Zwei Finger spreizen: Ansicht vergrößern", "Pellizca para ajustar el zoom.", "Pincez pour zoomer sur le terrain."},
        {"Two-finger tap: Right click", "Mit zwei Fingern tippen: Rechtsklick", "Toca con dos dedos para hacer clic derecho.", "Appui à deux doigts : clic droit."},
        {"Keep still; lift both within 0.25 sec", "Stillhalten und in 0,25 Sek. beide anheben", "Levanta ambos sin moverlos antes de 0,25 s.", "Levez les deux sans bouger sous 0,25 s."},
        {"Right click uses first finger position", "Der erste Finger bestimmt die Position.", "El primer dedo marca la posición.", "Le premier doigt donne la position."},
        {"Swipe up or down to scroll production", "Bauliste durch Wischen scrollen", "Desliza para recorrer la producción", "Balayez pour faire défiler la production"},
        {"Hold an icon 0.5s and release to pause", "Symbol 0,5 s halten und loslassen: Pause", "Mantén 0,5 s y suelta para pausar", "Appuyez 0,5 s et relâchez pour suspendre"},
        {"Hold again to cancel, tap to resume", "Erneut halten: Abbruch. Tippen: Weiter", "Mantén para cancelar, toca para reanudar", "Maintenez pour annuler, touchez pour reprendre"},
        {"Two-finger tap also pauses or cancels", "Auch mit zwei Fingern: Pause / Abbruch", "Dos dedos también pausan o cancelan", "Deux doigts pour suspendre ou annuler"},
        {"All Units: tap for units in view", "Alle: Antippen wählt sichtbare Einheiten", "Todas: toca para elegir las de la vista", "Toutes : touchez pour sélectionner à l'écran"},
        {"Double-tap for units across the map", "Doppeltippen: Einheiten auf der Karte", "Toca dos veces para todo el mapa", "Touchez deux fois pour toute la carte"},
        {"Scatter spreads out selected units", "Verteilen trennt gewählte Einheiten", "Dispersar separa las unidades elegidas", "Disperser écarte les unités choisies"},
        {"Hold ground 0.5 sec, release:", "Boden 0,5 Sek. halten und loslassen:", "Pulsa el suelo 0,5 s y suelta:", "Appuyez sur le sol 0,5 s et relâchez :"},
        {"Attack-move (without dragging)", "Angriffsmarsch (ohne Ziehen)", "Avanzar y atacar (sin arrastrar)", "Avancer et attaquer (sans glisser)"},
        {"Groups +: open the group panel", "Grupp. + öffnet die Gruppenleiste.", "Grupos + abre el panel de grupos.", "Groupes + ouvre le volet des groupes."},
        {"Tap group to recall; hold to assign", "Antippen zum Wählen, halten zum Zuweisen", "Toca para elegir, mantén para asignar.", "Touchez pour rappeler, tenez pour affecter."},
        {"Base: centre the camera on your base", "Basis: Kamera auf die Basis zentrieren", "Base: centra la cámara en tu base.", "Base : centrer la vue sur votre base."},
        {"Menu: Options, Save / Load and Resume.", "Menü: Optionen, Speichern, Laden, Fortsetzen", "Menú: opciones, guardar, cargar y continuar.", "Menu : options, sauvegarde et reprise."},
        {"Orders: Attack Move, Stop, Guard, Deploy, Cancel.", "Bef. öffnet die Befehlsleiste.", "Órdenes: atacar, parar, vigilar y desplegar.", "Ordres : attaque, arrêt, garde, déploiement."},
        {"Attack: choose a destination. Cancel clears it.", "Angriff: Ziel wählen. Abbruch beendet die Wahl.", "Ataque: elige destino. Cancelar lo borra.", "Attaque : visez. Annuler efface le choix."},
        {"Press Info, then choose a build icon or your unit.", "Info, dann Bausymbol oder Einheit wählen.", "Pulsa Info y elige un icono o una unidad.", "Info, puis icône de production ou unité."},
        {"Two-finger tap: pause / cancel production.", "Zwei Finger: Bau anhalten oder abbrechen.", "Dos dedos: pausar o cancelar producción.", "Deux doigts : suspendre ou annuler."},
        {"Phone Back opens Options; it does not quit.", "Zurück öffnet die Optionen.", "Atrás abre las opciones sin salir.", "Retour ouvre les options sans quitter."},
        {"Groups: tap to recall, hold to assign.", "Gruppen: tippen zum Wählen, halten zum Zuweisen.", "Grupos: toca para elegir, mantén para asignar.", "Groupes : appui bref pour rappeler, long pour lier."},
        {"Online matches keep their existing pause rules.", "Online gelten die üblichen Pausenregeln.", "En línea se mantienen las reglas de pausa.", "En ligne, les règles de pause restent actives."},
        {"Split puts Orders left and Groups right.", "Geteilt: Befehle links und Gruppen rechts.", "Dividido: órdenes izquierda, grupos derecha.", "Séparé : ordres à gauche, groupes à droite."},
        {"To move the panels, open Touch Controls", "Zum Verschieben im Spiel die Touchsteuerung", "Para mover paneles, abre Controles táctiles", "Pour déplacer les volets, ouvrez en jeu"},
        {"during a match and choose Customize Shortcuts.", "öffnen und Tasten anpassen wählen.", "en partida y elige Personalizar atajos.", "Commandes tactiles, Modifier les raccourcis."},
        {"Choose Move Panels, return to the battlefield,", "Leisten verschieben wählen, ins Spiel wechseln,", "Elige Mover paneles y vuelve al campo.", "Choisissez Déplacer puis revenez au jeu."},
        {"drag each panel, then tap Done.", "Leisten ziehen und auf Fertig tippen.", "Arrastra cada panel y pulsa Listo.", "Faites glisser les volets puis validez."},
        {"Confirm Placement: tap or drag a building", "Platzierung: Gebäude antippen oder ziehen,", "Confirmación: toca o mueve la vista previa", "Confirmation : touchez ou glissez le plan"},
        {"preview. Tap that tile again or use Place.", "dann Feld erneut oder Platzieren antippen.", "y toca la misma casilla o pulsa Colocar.", "puis retouchez la case ou appuyez sur Placer."},
        {"USB or Bluetooth mouse and keyboard", "Maus und Tastatur über USB oder Bluetooth", "Ratón y teclado USB o Bluetooth", "Souris et clavier USB ou Bluetooth"},
        {"Left click: Select or give orders", "Linksklick: auswählen oder Befehl geben", "Clic izquierdo: seleccionar o dar órdenes.", "Clic gauche : sélectionner ou commander."},
        {"Left drag: Select units in a box", "Links ziehen: Einheiten im Rahmen wählen", "Arrastra con el izquierdo para seleccionar.", "Glisser à gauche : sélection de zone."},
        {"Right click: Cancel / deselect", "Rechtsklick: abbrechen oder abwählen", "Clic derecho: cancelar o deseleccionar.", "Clic droit : annuler ou désélectionner."},
        {"Mouse wheel: Zoom battlefield", "Mausrad: Schlachtfeld zoomen", "Rueda: ajustar el zoom del campo.", "Molette : zoom sur le terrain."},
        {"Move cursor to edge: Scroll, if enabled", "Zeiger am Rand: scrollen, falls aktiviert", "Cursor al borde: mover si está activado.", "Curseur au bord : défilement si activé."},
        {"Keyboard: Standard game shortcuts", "Tastatur: übliche Spieltasten", "Teclado: atajos normales del juego.", "Clavier : raccourcis habituels du jeu."},
        {"Shift / Ctrl / Alt combinations work", "Kombinationen mit Umschalt, Strg und Alt", "Se admiten combinaciones Mayús/Ctrl/Alt.", "Combinaisons Maj, Ctrl et Alt possibles."},
        {"View or change bindings in Keyboard", "Belegung unter Tastatur ändern", "Consulta o cambia las teclas en Teclado.", "Modifiez les touches dans Clavier."},
        {"Text entry uses the US keyboard layout", "Texteingabe mit US-Tastaturbelegung", "Entrada de texto con teclado de EE. UU.", "Saisie avec disposition américaine."},
        {"Touch controls remain available", "Touchsteuerung bleibt verfügbar", "Los controles táctiles siguen activos.", "Les commandes tactiles restent actives."},
        {"Game Rules", "Spielregeln", "Reglas de juego", "Règles du jeu"},
        {"Start Game", "Spiel starten", "Iniciar partida", "Jouer"},
        {"Select Map", "Karte wählen", "Elegir mapa", "Choisir la carte"},
        {"Map Preview", "Kartenvorschau", "Vista del mapa", "Aperçu"},
        {"Player Colour", "Spielerfarbe", "Color del jugador", "Couleur du joueur"},
        {"Player Name", "Spielername", "Nombre del jugador", "Nom du joueur"},
        {"Skirmish Player Name", "Spielername im Gefecht", "Nombre en escaramuza", "Nom en escarmouche"},
        {"Skirmish Game Rules", "Gefechtsregeln", "Reglas de escaramuza", "Règles d'escarmouche"},
        {"Random Map", "Zufallskarte", "Mapa aleatorio", "Carte aléatoire"},
        {"Random Map Settings", "Zufallsoptionen", "Ajustes aleatorios", "Options aléatoires"},
        {"Randomize Settings", "Neu auslosen", "Ajustes al azar", "Au hasard"},
        {"Map Settings", "Kartenoptionen", "Ajustes del mapa", "Options de carte"},
        {"Terrain Settings", "Geländeoptionen", "Terreno", "Terrain"},
        {"Use Random Map", "Karte übernehmen", "Usar este mapa", "Utiliser la carte"},
        {"Select Campaign", "Kampagne wählen", "Elegir campaña", "Choisir la campagne"},
        {"Choose the next mission", "Nächste Mission wählen", "Elige la siguiente misión", "Choisir la mission suivante"},
        {"No installed campaigns were found.", "Keine Kampagnen installiert.", "No hay campañas instaladas.", "Aucune campagne installée."},
        {"No playable skirmish sides were found.", "Keine spielbaren Parteien gefunden.", "No hay facciones disponibles.", "Aucun camp jouable."},
        {"Could not save the random map settings.", "Kartenoptionen nicht gespeichert.", "No se pudieron guardar los ajustes.", "Impossible d'enregistrer les réglages."},
        {"Choose fewer AI players or a larger map.", "Weniger Gegner oder größere Karte wählen.", "Elige menos rivales o un mapa mayor.", "Moins d'adversaires ou une carte plus grande."},
        {"The selected map could not be opened.", "Karte konnte nicht geladen werden.", "No se pudo abrir el mapa.", "Impossible d'ouvrir la carte."},
        {"Type with your device keyboard.", "Mit der Gerätetastatur eingeben.", "Usa el teclado del dispositivo.", "Utilisez le clavier de votre appareil."}
    };
    for (auto const & label : labels) if (text == label.en) return label.caption();
    auto const split = text.find(": ");
    if (split == std::string::npos) return text;
    static constexpr MenuTranslation fields[] = {
        {"Scroll Rate", "Scrolltempo", "Desplazamiento", "Défilement"},
        {"Visual Details", "Grafikdetails", "Detalles", "Détails"},
        {"Sidebar Text", "Bautext", "Texto lateral", "Texte latéral"},
        {"Target Lines", "Ziellinien", "Líneas de tiro", "Lignes de tir"},
        {"Tooltips", "Hinweise", "Ayudas", "Infobulles"},
        {"Scroll Coasting", "Nachlauf", "Inercia", "Inertie"},
        {"Button size", "Tastengröße", "Tamaño", "Taille"},
        {"Spacing", "Abstand", "Espaciado", "Espacement"},
        {"Position", "Position", "Posición", "Position"},
        {"Swap pan / box drag", "Kamera und Auswahl tauschen", "Alternar cámara y selección", "Inverser vue et sélection"},
        {"Edge scrolling", "Randscrollen", "Mover en bordes", "Bords actifs"},
        {"Camera speed", "Kameratempo", "Velocidad de cámara", "Vitesse de caméra"},
        {"Double-tap", "Doppeltipp", "Doble toque", "Double appui"},
        {"Tactical shortcuts", "Schnelltasten", "Atajos tácticos", "Raccourcis"},
        {"Confirm Placement", "Bau bestätigen", "Confirmar posición", "Confirmer la pose"},
        {"Map", "Karte", "Mapa", "Carte"},
        {"Side", "Partei", "Bando", "Camp"},
        {"AI Players", "KI-Spieler", "Rivales IA", "Joueurs IA"},
        {"AI", "KI", "IA", "IA"},
        {"Tech Level", "Tech-Stufe", "Tecnología", "Niveau tech."},
        {"Crates", "Kisten", "Cajas", "Caisses"},
        {"Short Game", "Kurzspiel", "Juego corto", "Jeu court"},
        {"Fog of War", "Nebel", "Niebla", "Brouillard"},
        {"Starting Units", "Starteinheiten", "Unid. iniciales", "Unités initiales"},
        {"Game Speed", "Tempo", "Velocidad", "Vitesse"},
        {"Credits", "Geld", "Créditos", "Crédits"},
        {"Colour", "Farbe", "Color", "Couleur"},
        {"Starting Bases", "Startbasen", "Bases iniciales", "Bases initiales"},
        {"Destroyable Bridges", "Brückenschaden", "Dañar puentes", "Ponts fragiles"},
        {"MCV Redeploy", "MBF mobil", "Redesplegar VCM", "Redéployer VCM"},
        {"Multi Engineer", "Multi-Ing.", "Varios ing.", "Multi-ing."},
        {"Biome", "Biom", "Bioma", "Biome"},
        {"Time", "Zeit", "Hora", "Heure"},
        {"Width", "Breite", "Ancho", "Largeur"},
        {"Height", "Höhe", "Alto", "Hauteur"},
        {"Seed", "Startwert", "Semilla", "Graine"},
        {"Tiberium Wildlife", "Tib.-Fauna", "Fauna tib.", "Faune tib."},
        {"Veinholes", "Adern", "Venas", "Veines"},
        {"Ion Storms", "Ionenstürme", "Tormentas", "Orages ion."},
        {"Blue Tiberium", "Blaues Tib.", "Tib. azul", "Tib. bleu"},
        {"Time Changes", "Tag/Nacht", "Día/noche", "Jour/nuit"},
        {"Hills", "Hügel", "Colinas", "Collines"},
        {"Water", "Wasser", "Agua", "Eau"},
        {"Cliffs", "Klippen", "Riscos", "Falaises"},
        {"Accessibility", "Zugang", "Acceso", "Accès"},
        {"Tiberium Amount", "Tib.-Menge", "Tiberio", "Tibérium"},
        {"Tiberium Fields", "Tib.-Felder", "Campos tib.", "Champs tib."},
        {"Cities", "Städte", "Ciudades", "Villes"},
        {"Vegetation", "Bewuchs", "Vegetación", "Végétation"}
    };
    for (auto const & field : fields) {
        if (text.compare(0, split, field.en) != 0) continue;
        auto value = text.substr(split + 2);
        value = Localized_Menu_Value(value);
        return std::string(field.caption()) + ": " + value;
    }
    return text;
}

std::string Menu_Label(char const * text)
{
    if (Android_Russian_Game()) {
        char const * russian = Android_Menu_String(text);
        if (russian != text) return russian;
    }
    struct Label { char const * Text; int ID; };
    static Label const labels[] = {
        {"Options", TXT_TAB_BUTTON_CONTROLS}, {"Options Menu", TXT_OPTIONS_MENU},
        {"Resume Mission", TXT_RESUME_MISSION}, {"Cancel", TXT_CANCEL},
        {"Yes", TXT_YES}, {"No", TXT_NO}, {"OK", TXT_OK},
        {"Easy", TXT_EASY}, {"Normal", TXT_NORMAL}, {"Hard", TXT_HARD}
    };
    for (auto const & label : labels)
        if (strcmp(text, label.Text) == 0) return Android_Fetch_String(label.ID);
    auto lobby = Lobby_Text(text);
    if (lobby != text) return lobby;
    auto const * label = Android_Menu_String(text);
    return Has_Menu_Translations() ? Localized_Menu_Label(label) : std::string(label);
}

std::string Parameter_Label(char const * name, std::string const & value)
{
	return std::string(Android_Russian_Game() ? Menu_Label(name) : name) + ": " + value;
}

std::string Lobby_Status_Label(std::string const & status)
{
	if (!Android_Russian_Game()) return status;
	constexpr std::string_view connecting = "Connecting to ";
	constexpr std::string_view connected = "Connected: ";
	if (status.starts_with(connecting))
		return std::string(Menu_Label("Connecting to")) + " " + status.substr(connecting.size());
	if (status.starts_with(connected))
		return Parameter_Label("Connected", status.substr(connected.size()));
	return Menu_Label(status.c_str());
}

std::string Shorten_Label(std::string const & text, size_t limit, char const * suffix = "")
{
	if (text.size() <= limit) return text;
	return text.substr(0, UTF8::Boundary_Before(text.c_str(), limit - strlen(suffix))) + suffix;
}

struct Choice {
	int ID;
	std::string Text;
	int X, Y, Width;
	bool Enabled = true;
};

Surface * Menu_Art(char const * name)
{
	Surface * art = SurfaceCache.GetSurface(name);
	if (art == nullptr && SurfaceCache.CachePCX(name)) art = SurfaceCache.GetSurface(name);
	return art;
}

void Draw_Menu_Panel(Rect const & rect)
{
	LogicalSurface->Fill_Rect(rect, DSurface::Build_Hicolor_Pixel(0, 80, 88));
	if (Surface * back = Menu_Art("dbak6440.pcx")) {
		SurfaceCache.Draw(rect, *LogicalSurface, *back);
	}
	for (int side = 0; side < 2; ++side) {
		if (Surface * bar = Menu_Art(side ? "rightbar.pcx" : "leftbar.pcx")) {
			SurfaceCache.Draw(Rect(side ? rect.X + rect.Width - bar->Get_Width() : rect.X,
				rect.Y, bar->Get_Width(), rect.Height), *LogicalSurface, *bar);
		}
	}
	char const * corners[] = {"bar_ul.pcx", "bar_ur.pcx", "bar_ll.pcx", "bar_lr.pcx"};
	for (int i = 0; i < 4; ++i) {
		if (Surface * corner = Menu_Art(corners[i])) {
			Rect destination((i & 1) ? rect.X + rect.Width - corner->Get_Width() : rect.X,
				(i & 2) ? rect.Y + rect.Height - corner->Get_Height() : rect.Y,
				corner->Get_Width(), corner->Get_Height());
			LogicalSurface->Blit_From(destination, *corner, corner->Get_Rect());
		}
	}
}

class MenuButton : public TextButtonClass {
public:
	using TextButtonClass::TextButtonClass;
    bool Informational = false;

protected:
	void Draw_Background(void) override
	{
        if (IsNoBackground) return;
		char name[32];
		Surface * pieces[3];
		char const * positions[] = {"li", "mi", "ri"};
		for (int i = 0; i < 3; ++i) {
			snprintf(name, sizeof(name), "b%ce_%s%d.pcx", IsPressed ? 'd' : 'u', positions[i], Height <= 24 ? 24 : 30);
			pieces[i] = Menu_Art(name);
		}
		if (!pieces[0] || !pieces[1] || !pieces[2]) {
			TextButtonClass::Draw_Background();
			return;
		}
		int const left = pieces[0]->Get_Width(), right = pieces[2]->Get_Width();
		SurfaceCache.Draw(Rect(X, Y, left, Height), *LogicalSurface, *pieces[0]);
		SurfaceCache.Draw(Rect(X + left, Y, Width - left - right, Height), *LogicalSurface, *pieces[1]);
		SurfaceCache.Draw(Rect(X + Width - right, Y, right, Height), *LogicalSurface, *pieces[2]);
	}

    void Draw_Text(char const * text) override
    {
        if (!text || !*text) return;
        static std::unique_ptr<ConvertClass> converter;
        if (!converter) {
            PaletteClass palette(RGBClass(0,0,0));
            palette[1] = RGBClass(255,255,255);
            palette[2] = RGBClass(160,160,160);
            converter = std::make_unique<ConvertClass>(palette, palette, *LogicalSurface);
        }
        unsigned char remap[16];
        std::fill_n(remap,16,IsDisabled && !Informational ? 2 : 1);
        remap[0] = 0; remap[2] = remap[3] = 3;
        FontClass const * font = Font_From_TPF(TPF_BUTTON);
        int const offset = IsPressed ? 1 : 0;
        font->Print(text, *LogicalSurface, Rect(X,Y,Width,Height),
            Point2D((Width-font->String_Pixel_Width(text))/2+offset, (Height-font->Get_Height())/2+offset),
            *converter,remap);
    }
};

class Menu {
	bool PreviousMenuState;
	bool const LiveMatch;
	Surface * const GameSurface;
	std::unique_ptr<DSurface> MenuSurface;
public:
	DSurface Background;
	explicit Menu(bool liveMatch = false) : PreviousMenuState(AndroidMenuActive.exchange(true)),
		LiveMatch(liveMatch), GameSurface(LogicalSurface),
		Background(VisibleSurface->Get_Width(), VisibleSurface->Get_Height())
	{
        ++touch_shortcuts::menuDepth;
        touch_shortcuts::panel.frame(false);
        touch_shortcuts::groupsPanel.frame(false);
        if (ScenarioActive) Map.Abort_Drag_Select();
		Background.Blit_From(*VisibleSurface);
		if (LiveMatch) MenuSurface = std::make_unique<DSurface>(Background.Get_Width(), Background.Get_Height());
	}
	~Menu() { --touch_shortcuts::menuDepth; AndroidMenuActive = PreviousMenuState; if (!PreviousMenuState && ScenarioActive) Android_Video_Reset_Input_View(); }
	Menu(Menu const &) = delete;
	Menu & operator=(Menu const &) = delete;

	int Show(char const * title, std::vector<Choice> const & choices,
		std::vector<std::string> const & lines = {}, bool compact = false, std::function<bool()> poll = {}, bool numeric_input = false,
		std::function<void(int)> decorate = {}, bool translate_lines = true)
	{
		int const ox = (HiddenSurface->Get_Width() - 640) / 2;
		if (!numeric_input) Keyboard->Clear();
		Surface * const page = MenuSurface ? static_cast<Surface *>(MenuSurface.get()) : HiddenSurface;
		if (LiveMatch && !GameActive) return 0;
		LogicalSurface = page;
		page->Blit_From(Background);
		int compact_height = 240;
		for (auto const & item : choices) compact_height = std::max(compact_height, item.Y + 24 + 20 - 110);
		Draw_Menu_Panel(compact ? Rect(180 + ox, 110, 280, compact_height) : Rect(90 + ox, 28, 460, 424));
		if (!compact) {
			auto const headingText = Menu_Label(title);
			MenuButton heading(0, headingText.c_str(), TPF_BUTTON, 110 + ox, 42, 420, 26, false, true);
			heading.Draw_Me(true);
		}
		for (size_t i = 0; i < lines.size(); ++i) {
			auto detail = Has_Menu_Translations() && (!strcmp(title, "Skirmish") || !strcmp(title, "Player Name") || !strcmp(title, "New Campaign") || !strcmp(title, "About OpenTS-A")
                || !strcmp(title, "Support OpenTS-A") || !strcmp(title, "Tactical Controls")
                || !strcmp(title, "Controls Guide") || !strcmp(title, "Control Schemes")
                || !strcmp(title, "Modern Touch") || !strcmp(title, "Mouse + Keyboard")
                || !strcmp(title, "Shortcuts and Placement"))
                ? Localized_Menu_Label(lines[i]) :
                (!strcmp(title, "Review Chat Report") || (!strcmp(title, "Lobby Chat") && lines[i] != "No messages yet." && lines[i] != "Lobby chat is muted.")
                    || ((!strcmp(title, "Public Profile") || !strcmp(title, "Player Stats")) && i == 0 && lines.size() > 1)
                    ? lines[i] : Lobby_Text(lines[i]));
			if (translate_lines && Android_Russian_Game() && strcmp(title, "Name Your Save") && strcmp(title, "Lobby Chat") && strcmp(title, "Review Chat Report")) detail = Menu_Label(detail.c_str());
			MenuButton line(0, detail.c_str(), TPF_BUTTON, 108 + ox, 78 + int(i) * 20, 424, 20, false, true);
			line.Draw_Me(true);
		}
		if (decorate) decorate(ox);
		std::vector<std::string> captions;
        captions.reserve(choices.size()); // Buttons may retain c_str() through the input loop.
        std::vector<std::unique_ptr<TextButtonClass>> buttons;
		GadgetClass * list = nullptr;
		for (Choice const & item : choices) {
			bool const verbatim = item.ID >= 100 && (!strcmp(title, "Report Chat") || !strcmp(title, "Choose Profile")
                || !strcmp(title, "Public Rooms") || (item.ID >= 300 && item.ID < 400));
            captions.push_back(verbatim ? item.Text : Menu_Label(item.Text.c_str()));
			auto button = std::make_unique<MenuButton>(item.ID, captions.back().c_str(), TPF_BUTTON,
				item.X + ox, item.Y, item.Width, compact ? 24 : 30);
			if (list) button->Add(*list);
			else list = button.get();
			if (!item.Enabled) button->Disable();
            button->Informational = item.ID >= 30 && item.ID <= 32;
			buttons.push_back(std::move(button));
		}
        list->Draw_All();
        VisibleSurface->Blit_From(*page);
        auto * initial = static_cast<DSurface *>(VisibleSurface);
        Android_Video_Present(initial->Get_Buffer(), initial->Get_Width(), initial->Get_Height(), initial->Stride(), false, true);
		for (;;) {
			if (LiveMatch && !Session.NetOpen && !Session.Suspended) {
				// The Options dialog owns input while the normal network frame runs.
				LogicalSurface = GameSurface;
				if (Main_Loop()) return 0;
				LogicalSurface = page;
			} else {
				Call_Back();
			}
			if (poll && poll()) return -1;
			unsigned const input = list->Input();
			list->Draw_All();
			VisibleSurface->Blit_From(*page);
			auto * visible = static_cast<DSurface *>(VisibleSurface);
			// The snapshot is already transformed into display coordinates.
			Android_Video_Present(visible->Get_Buffer(), visible->Get_Width(), visible->Get_Height(), visible->Stride(), false, true);
            if (numeric_input && !(input & (KN_BUTTON | KN_RLSE_BIT))) {
                int const key = input & 0xff;
                if (key >= '0' && key <= '9') return 100 + key - '0';
                if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9) return 100 + key - VK_NUMPAD0;
                if (key == VK_BACK) return 12;
                if (key == VK_RETURN) return 13;
                if (key == VK_TAB || key == VK_LEFT || key == VK_RIGHT) return 15;
            }
			if (input == KN_ESC) return 0;
			for (Choice const & item : choices) {
				if (item.Enabled && input == (unsigned(item.ID) | KN_BUTTON)) {
					Keyboard->Clear();
					return item.ID;
				}
			}
			if (!LiveMatch || Session.NetOpen || Session.Suspended) Sleep(16);
		}
	}

	bool Confirm(char const * title, char const * detail)
	{
		return Show(title, {{1, "Confirm", 150, 360, 150}, {2, "Cancel", 340, 360, 150}}, {detail}) == 1;
	}

	void Message(char const * title, char const * detail, bool translate_detail = true)
	{
		Show(title, {{1, "Back", 220, 390, 200}}, {detail}, false, {}, false, {}, translate_detail);
	}
};
#include "tactical_menu.inc"


static std::string Select_Campaign_Mission(Menu & menu, char const * title,
	std::vector<std::string> const & missions, std::string const & selected, std::function<bool()> poll)
{
	constexpr size_t pageSize = 5;
	constexpr int firstMission = 1000;
	auto const current = std::find(missions.begin(), missions.end(), selected);
	size_t page = current == missions.end() ? 0 : size_t(current - missions.begin()) / pageSize;
	for (;;) {
		std::vector<Choice> choices;
		for (size_t i = page * pageSize; i < missions.size() && i < (page + 1) * pageSize; ++i) {
			auto const & id = missions[i];
			auto const * mission = AndroidLanProbe::Campaign_Mission(id);
			CCFileClass file(mission->File);
			choices.push_back({firstMission + int(i), std::string(id == selected ? "* " : "") + mission->Label,
				110, 115 + int(i % pageSize) * 44, 420, file.Is_Available()});
		}
		choices.insert(choices.end(), {{1, "Previous", 110, 390, 125, page > 0},
			{2, "Next", 257, 390, 125, (page + 1) * pageSize < missions.size()},
			{3, "Back", 405, 390, 125}});
		int const choice = menu.Show(title, choices, {}, false, poll);
		if (choice == 1 && page > 0) { --page; continue; }
		if (choice == 2 && (page + 1) * pageSize < missions.size()) { ++page; continue; }
		if (choice >= firstMission && size_t(choice - firstMission) < missions.size()) {
			return missions[choice - firstMission];
		}
		return {};
	}
}


std::string Compose_Chat(Menu & menu, std::string const & title, std::function<bool()> interrupted = {}, bool roomCode = false, bool playerName = false)
{
	auto request = [](std::string const & method, std::string const & name = {}) {
		return Android_Room_Request(method, "", "", name, "", 0, 0, 0);
	};
	if (!request(playerName ? "CHAT_PLAYER_NAME" : roomCode ? "CHAT_ROOM_CODE" : "CHAT_OPEN", Lobby_Text(title)).empty()) return {};
	std::string result;
	menu.Show(playerName ? "Player Name" : "Chat", {{1, "Cancel", 220, 395, 200}}, {roomCode ? "Paste the code copied by the host." : "Type with your device keyboard."}, false, [&] {
		result = request("CHAT_POLL");
		return !result.empty() || (interrupted && interrupted());
	});
	if (result.empty()) request("CHAT_CANCEL");
	if (result.compare(0, 5, "send:") != 0) return {};
	std::string text;
	for (size_t i = 5; i < result.size(); ++i) {
		unsigned char const ch = result[i];
		if (ch >= 32 && ch <= 126) text += char(ch);
		else if ((ch & 0xc0) != 0x80) text += '?';
	}
	auto const first = text.find_first_not_of(' ');
	if (first == std::string::npos) return {};
	return text.substr(first, text.find_last_not_of(' ') - first + 1);
}

void Report_Chat(Menu & menu, std::vector<std::string> const & history, char const * context,
	std::function<bool()> poll = {})
{
	std::vector<Choice> choices;
	size_t const start = history.size() > 6 ? history.size() - 6 : 0;
	for (size_t i = start; i < history.size(); ++i) {
		auto const & message = history[i];
		auto label = message.size() > 46 ? message.substr(0, 43) + "..." : message;
		choices.push_back({100 + int(i), std::move(label), 110, 116 + int(i - start) * 42, 420});
	}
	choices.push_back({1, "Back", 220, 395, 200});
	int const choice = menu.Show("Report Chat", choices, {"Report one message with the last 10 for context."}, false, poll);
	if (choice < 100 || size_t(choice - 100) >= history.size()) return;
	size_t const selected = size_t(choice - 100);
	size_t const first = history.size() > 10 ? history.size() - 10 : 0;
	std::vector<std::string> lines;
	std::string report = std::string(context) + "\n\n";
	for (size_t i = first; i < history.size(); ++i) {
		auto const message = (i == selected ? "[Reported] " : "") + history[i];
		report += message + "\n";
		for (size_t j = 0; j < message.size(); j += 46) lines.push_back(message.substr(j, 46));
	}

	constexpr size_t pageSize = 14;
	size_t page = 0;
	for (;;) {
		auto const end = std::min(page + pageSize, lines.size());
		int const action = menu.Show("Review Chat Report", {{1, "Open Email Draft", 110, 395, 155},
			{2, "Cancel", 270, 395, 85}, {3, "Previous", 360, 395, 80, page > 0},
			{4, "Next", 445, 395, 85, end < lines.size()}},
			std::vector<std::string>(lines.begin() + page, lines.begin() + end), false, poll);
		if (action == 3) page -= pageSize;
		else if (action == 4) page += pageSize;
		else {
			if (action == 1) Android_Room_Request("CHAT_REPORT", "", "", report, "", 0, 0, 0);
			return;
		}
	}
}

void Lobby_Chat(Menu & menu, AndroidLanProbe & probe, std::function<void()> tick)
{
	auto unavailable = [&] { return !probe.Connected || probe.Starting(); };
	while (!unavailable()) {
		auto const history = probe.ChatHistory;
		std::vector<std::string> lines;
		for (size_t i = history.size() > 6 ? history.size() - 6 : 0; i < history.size(); ++i) {
			auto const & line = history[i];
			for (size_t start = 0; start < line.size(); start += 46)
				lines.push_back(line.substr(start, 46));
		}
		if (lines.size() > 14) lines.erase(lines.begin(), lines.end() - 14);
		if (probe.ChatMuted) lines = {"Lobby chat is muted."};
		if (lines.empty()) lines.push_back("No messages yet.");
		int const action = menu.Show("Lobby Chat", {{1, "Write", 110, 395, 100, !probe.ChatMuted},
			{3, probe.ChatMuted ? "Unmute" : "Mute", 215, 395, 100},
			{4, "Report", 325, 395, 100, !history.empty()}, {2, "Back", 430, 395, 100}}, lines, false, [&] {
			tick();
			return unavailable() || history != probe.ChatHistory;
		});
		if (action == -1) continue;
		if (action == 3) { probe.ChatMuted = !probe.ChatMuted; continue; }
		if (action == 4) {
			Report_Chat(menu, history, "Lobby chat", [&] { tick(); return unavailable(); });
			continue;
		}
		if (action != 1) return;
		auto const message = Compose_Chat(menu, "Message everyone in the lobby", [&] {
			tick();
			return unavailable();
		});
		if (!message.empty() && !unavailable()) probe.Send_Chat(message);
	}
}

std::string Room_Token(size_t length)
{
	std::random_device random;
	std::string token;
	for (size_t i = 0; i < length; ++i) token += "0123456789abcdef"[random() & 15];
	return token;
}

std::string Browse_Public_Rooms(Menu & menu)
{
	for (;;) {
		auto request = std::async(std::launch::async, [] {
			return Android_Room_Request("GET", "", "", "", "", AndroidLanProbe::PROTOCOL, 0, 0);
		});
		int const loading = menu.Show("Public Rooms", {{1, "Back", 220, 390, 200}},
			{"Loading public rooms..."}, false, [&] {
				return request.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
			});
		if (loading >= 0) return {};
		std::string const data = request.get();
		if (!data.empty() && data.front() == '!') {
			menu.Message("Public Rooms", data.c_str() + 1);
			return {};
		}
		std::vector<std::string> addresses;
		std::vector<std::string> labels;
		std::istringstream entries(data);
		std::string entry;
		while (std::getline(entries, entry)) {
			auto const separator = entry.find('\t');
			if (separator == std::string::npos) continue;
			addresses.push_back(entry.substr(0, separator));
			labels.push_back(entry.substr(separator + 1, 46));
		}
		size_t offset = 0;
		for (;;) {
			std::vector<Choice> choices{{1, "Back", 125, 390, 120}, {2, "Refresh", 260, 390, 120},
				{3, "Next", 395, 390, 120, labels.size() > 5}, {4, "Enter Room Code", 220, 340, 200, Android_Has_Relay()}};
			for (size_t index = offset; index < labels.size() && index < offset + 5; ++index)
				choices.push_back({100 + int(index), labels[index], 100, 145 + int(index - offset) * 43, 440});
			int const selected = menu.Show("Public Rooms", choices, {labels.empty() ?
				"No compatible rooms with open seats." : "Select a room to join."});
			if (selected == 0 || selected == 1) return {};
			if (selected == 2) break;
			if (selected == 4) {
				auto code = Compose_Chat(menu, "Enter public room code", {}, true);
				if (code.empty()) continue;
				for (char & ch : code) if (ch >= 'A' && ch <= 'F') ch += 'a' - 'A';
				if (code.size() == 32 && code.find_first_not_of("0123456789abcdef") == std::string::npos)
					return "relay:" + code;
				menu.Message("Room Code", "Paste the 32-character code copied by the host.");
			}
			if (selected == 3) offset = offset + 5 < labels.size() ? offset + 5 : 0;
			if (selected >= 100 && size_t(selected - 100) < addresses.size()) return addresses[selected - 100];
		}
	}
}

constexpr std::array<char const *, AndroidLanProbe::MAX_SEATS + 1> Lobby_Colours{
	"Gold", "Red", "Blue", "Green", "Orange", "Cyan", "Purple", "Pink", "Auto"
};

std::string Lobby_Team(unsigned char team)
{
	return team == AndroidLanProbe::SPECTATOR ? "Spectator" : team == 0 ? "None" : std::to_string(team);
}

std::string Request_Profile(Menu & menu, std::string const & operation, std::string name = {}, std::function<void()> tick = {})
{
	auto request = std::async(std::launch::async, [operation, name] {
		return Android_Room_Request(operation, "", "", name, "", 0, 0, 0);
	});
	menu.Show("Public Profile", {{1, "Please wait", 220, 390, 200, false}}, {"Contacting the profile service..."}, false, [&] {
		if (tick) tick();
		return request.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
	});
	return request.get();
}

void Public_Profile_Menu(Menu & menu)
{
	std::string data = Request_Profile(menu, "PROFILE_GET");
	std::string name;
	for (;;) {
		std::vector<std::string> lines;
		if (!data.empty() && data.front() == '!') {
			lines.push_back(data.substr(1));
		} else {
			std::string line;
			std::istringstream input(data);
			while (std::getline(input, line)) lines.push_back(std::move(line));
			if (!lines.empty()) name = lines.front();
		}
		size_t offset = 0;
		for (;;) {
			std::vector<std::string> visible;
			for (size_t i = offset; i < lines.size() && i < offset + 13; ++i) visible.push_back(lines[i].substr(0, 58));
			int result = menu.Show("Public Profile", {{5, "Create Profile", 100, 355, 210}, {1, "Edit Name", 320, 355, 210, !name.empty()},
				{2, "Refresh", 105, 395, 135}, {3, "Next", 250, 395, 135, lines.size() > 13},
				{4, "Back", 395, 395, 135}}, visible);
			if (result == 0 || result == 4) return;
			if (result == 3) { offset = offset + 13 < lines.size() ? offset + 13 : 0; continue; }
			if (result == 2) { data = Request_Profile(menu, "PROFILE_GET"); break; }
			if (result != 1 && result != 5) continue;
			bool const create = result == 5;
			std::string draft = create ? "" : name;
			std::string const keys = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
			for (;;) {
				std::vector<Choice> choices;
				for (size_t i = 0; i < keys.size(); ++i)
					choices.push_back({100 + int(i), std::string(1, keys[i]), 110 + int(i % 9) * 47, 130 + int(i / 9) * 43, 42});
				choices.insert(choices.end(), {{1, "Delete", 110, 320, 100}, {2, "Space", 215, 320, 100},
					{3, "Save", 320, 320, 100, draft.find_first_not_of(' ') != std::string::npos}, {4, "Back", 425, 320, 100}});
				int const key = menu.Show("Profile Name", choices, {draft.empty() ? "Choose a public display name" : draft});
				if (key == 0 || key == 4) break;
				if (key == 1 && !draft.empty()) draft.pop_back();
				if (draft.size() < 23 && key >= 100 && size_t(key - 100) < keys.size()) draft += keys[key - 100];
				if (draft.size() < 23 && key == 2) draft += ' ';
				if (key == 3) {
					auto result = Request_Profile(menu, create ? "PROFILE_CREATE" : "PROFILE_SAVE", draft);
					if (!result.empty()) menu.Message("Public Profile", result.c_str() + 1);
					else data = Request_Profile(menu, "PROFILE_GET");
					break;
				}
			}
			break;
		}
	}
}

void Lobby_Profile(Menu & menu, std::string const & id, std::function<void()> tick, std::function<bool()> starting)
{
	auto data = Request_Profile(menu, "PROFILE_LOOKUP", id, tick);
	std::vector<std::string> lines;
	if (!data.empty() && data.front() == '!') {
		lines.push_back(data.substr(1));
	} else {
		std::istringstream input(data);
		std::string line;
		while (std::getline(input, line)) lines.push_back(line.substr(0, 58));
	}
	for (size_t offset = 0; !starting();) {
		size_t const end = std::min(offset + 14, lines.size());
		int const action = menu.Show("Player Stats", {{1, "Back", 110, 395, 200},
			{2, "Next", 330, 395, 200, lines.size() > 14}},
			std::vector<std::string>(lines.begin() + offset, lines.begin() + end), false,
			[&] { tick(); return starting(); });
		if (action != 2) return;
		offset = end < lines.size() ? end : 0;
	}
}

struct Lobby_Map_Preview {
	std::string File;
	Rect Bounds;
	std::array<int, AndroidLanProbe::MAX_SEATS> Waypoints{};
	int Width = 0;
	MapPreviewClass Picture;
	bool HasPicture = false;

	void Load(std::string const & filename)
	{
		File = filename;
		HasPicture = false;
		Waypoints.fill(0);
		Width = 0;
		if (filename.empty()) return;
		CCFileClass file(filename.c_str());
		CCINIClass ini;
		if (!ini.Load(file, false)) return;
		auto const map = ini.Get_Rect("Map", "Size", Rect(0, 0, 0, 0));
		Width = map.Width;
		Bounds = ini.Get_Rect("Map", "LocalSize", Rect(0, 0, map.Width, map.Height * 2));
		if (Width <= 0 || Width > 1024 || Bounds.Width <= 0 || Bounds.Width > 1024
			|| Bounds.Height <= 0 || Bounds.Height > 2048) { Width = 0; return; }
		for (size_t i = 0; i < Waypoints.size(); ++i) {
			int const cell = ini.Get_Int("Waypoints", std::to_string(i).c_str(), 0);
			if (cell > 0) Waypoints[i] = cell;
		}
		auto const size = ini.Get_Rect("Preview", "Size", Rect(0, 0, 0, 0));
		HasPicture = size.Width > 0 && size.Width <= 512 && size.Height > 0 && size.Height <= 512
			&& ini.Is_Present("PreviewPack") && Picture.Read_INI(ini);
	}

	void Draw(Rect area, AndroidLanProbe const * probe = nullptr)
	{
		LogicalSurface->Fill_Rect(area, DSurface::Build_Hicolor_Pixel(18, 30, 26));
		if (Bounds.Width <= 0 || Bounds.Height <= 0 || Width <= 0) return;
		auto * picture = HasPicture ? Picture.Get_Preview_Surface() : nullptr;
		int const width = picture ? picture->Get_Width() : Bounds.Width * 2;
		int const height = picture ? picture->Get_Height() : Bounds.Height;
		int const w = std::max(1, std::min(area.Width, area.Height * width / height));
		int const h = std::max(1, std::min(area.Height, area.Width * height / width));
		Rect const frame(area.X + (area.Width - w) / 2, area.Y + (area.Height - h) / 2, w, h);
		if (picture) {
			picture->Lock();
			LogicalSurface->Lock();
			for (int y = 0; y < h; ++y)
				for (int x = 0; x < w; ++x)
					LogicalSurface->Put_Pixel(Point2D(frame.X + x, frame.Y + y),
						picture->Get_Pixel(Point2D(x * width / w, y * height / h)));
			LogicalSurface->Unlock();
			picture->Unlock();
		}
		auto const roster = probe ? probe->Roster() : std::vector<AndroidLanProbe::Seat>{};
		std::vector<unsigned char> colours;
		if (probe) probe->Resolve_Colours(colours);
		constexpr int rgb[][3] = {{205,156,25}, {181,37,34}, {38,87,185}, {28,126,54},
			{180,84,27}, {4,120,135}, {133,58,155}, {169,71,115}, {57,62,55}};
		for (size_t i = 0; i < Waypoints.size(); ++i) {
			if (!Waypoints[i]) continue;
			int const px = Waypoints[i] % 1000, py = Waypoints[i] / 1000;
			int const u = Width / 2 + ((px - py + (Width & 1)) >> 1) - Bounds.X;
			int const v = px + py - Width - Bounds.Y;
			int const x = frame.X + std::clamp(u * w / Bounds.Width, 0, w - 1);
			int const y = frame.Y + std::clamp(v * h / Bounds.Height, 0, h - 1);
			auto const seat = std::find_if(roster.begin(), roster.end(), [&](auto const & item) {
				return item.Info.Spawn == int(i);
			});
			auto const colour = seat == roster.end() ? AndroidLanProbe::AUTO_COLOUR : colours[seat->Slot];
			auto const & shade = rgb[colour];
			Rect const marker(std::clamp(x - 8, area.X, area.X + area.Width - 16),
				std::clamp(y - 8, area.Y, area.Y + area.Height - 16), 16, 16);
			LogicalSurface->Fill_Rect(marker, DSurface::Build_Hicolor_Pixel(shade[0], shade[1], shade[2]));
			auto const number = std::to_string(i + 1);
			MenuButton label(0, number.c_str(), TPF_BUTTON, marker.X, marker.Y, 16, 16, false, true);
			label.Draw_Me(true);
		}
	}
};

void Lobby_Game_Rules(Menu & menu, AndroidLanProbe & lobby, std::function<void()> tick)
{
    if(lobby.Is_Co_Commanders()){
        using Rules=AndroidLanProbe::MatchRules;
        bool host=lobby.Is_Host();
        while(lobby.Is_Co_Commanders() && !lobby.Starting() && (host || lobby.Connected)){
            auto rules=lobby.Rules();
            auto rev=lobby.Revision;
            std::vector<Choice> buttons={{1,rules.Assigned()?"Assign responsibilities ON":"Assign responsibilities OFF",110,173,420,host}};
            int y=212;
            for(auto const& seat:lobby.Roster()){
                if(seat.Slot>=4)continue;
                buttons.push_back({10+int(seat.Slot),seat.Info.Name+" - "+Rules::Duty_Name(rules.Duty(seat.Slot)),110,y,420,host && rules.Assigned()});
                y+=38;
            }
            buttons.push_back({2,"Back",220,390,200});
            int pick=menu.Show("Co-Commander Game Rules",buttons,
                {"Economy builds structures and harvesters.","Defence builds defences. Assault trains units.",
                 "Unassigned duties are open to everyone.","All commanders can move units and fight."},false,[&]{
                     tick();return lobby.Starting() || (!host && !lobby.Connected) || lobby.Revision!=rev;
                 });
            if(pick<0)continue;
            if(pick==0 || pick==2)break;
            if(!host)continue;
            if(pick==1){rules.Flags^=Rules::Responsibilities;rules.TruceMinutes=0;}
            if(pick>=10 && pick<14)rules.Assign(pick-10,(rules.Duty(pick-10)+1)%4);
            lobby.Set_Rules(rules);
        }
        return;
    }
	using Rules = AndroidLanProbe::MatchRules;
	struct ToggleRule { Rules::Flag Flag; char const * Label; };
	static constexpr ToggleRule toggles[] = {
		{Rules::ShortGame, "Short Game"}, {Rules::Crates, "Crates"},
		{Rules::Fog, "Fog of War"}, {Rules::Bridges, "Breakable Bridges"},
		{Rules::Redeploy, "MCV Redeploy"}, {Rules::MultiEngineer, "Multi Engineer"},
		{Rules::BuildOffAlly, "Build off Allies"}, {Rules::Alliances, "In-match Alliances"},
		{Rules::HarvesterTruce, "Harvester Immunity"}, {Rules::Bases, "Starting Bases"},
		{Rules::NoEngineerAttacks, "No Engineer Attacks"}, {Rules::NoHarvesterScouting, "No Harv. Scouting"},
		{Rules::NoHarvesterBombing, "No Harv. Bombing"}, {Rules::NoSuperweapons, "No Superweapons"},
		{Rules::OneFactoryPerType, "1 Factory per Type"}, {Rules::RemakeOnDesync, "Remake on Desync"},
		{Rules::ForfeitOnQuit, "Quit = Forfeit"}, {Rules::SwapStartsOnRematch, "Swap Starts"},
		{Rules::NoSpectatorAdvice, "No Coaching"}, {Rules::NoBuildingPastMiddle, "No Build Past Mid"},
	};
	static constexpr unsigned char truce[] = {0, 3, 5, 10, 15};
	bool house = false;
	while (!lobby.Starting() && (lobby.Is_Host() || lobby.Connected)) {
		bool const host = lobby.Is_Host();
		auto rules = lobby.Rules();
		unsigned int const credits = lobby.Credits;
		std::vector<Choice> choices;
		auto add = [&](int id, std::string label) {
			int const index = int(choices.size());
			choices.push_back({id, std::move(label), 104 + (index % 2) * 220, 122 + (index / 2) * 36, 212, host});
		};
		if (house) {
			add(24, rules.TruceMinutes ? "No Rush: " + std::to_string(rules.TruceMinutes) + " min" : "No Rush: Off");
		} else {
			add(20, "Starting Credits: " + std::to_string(credits));
			add(21, "Starting Units: " + std::to_string(rules.Units));
			add(22, "Starting Speed: " + std::to_string(7 - rules.Speed));
			add(23, "Tech Level: " + std::to_string(rules.Tech));
		}
		constexpr size_t engineOptions = 10;
		for (size_t i = house ? engineOptions : 0; i < (house ? std::size(toggles) : engineOptions); ++i)
			add(100 + int(i), std::string(toggles[i].Label) + (rules.Flags & toggles[i].Flag ? ": On" : ": Off"));
		choices.push_back({1, "Back", 110, 395, 120});
		choices.push_back({2, house ? "Game Settings" : "House Rules", 235, 395, 160});
		choices.push_back({3, "Reset Defaults", 400, 395, 130, host});
		auto const revision = lobby.Revision;
		int const picked = menu.Show(house ? "House Rules" : "Game Rules", choices,
			house ? std::vector<std::string>{"Players enforce these agreements.", "Tap Ready to accept both sets of rules."}
				: std::vector<std::string>{host ? "Changes clear everyone's Ready status." : "Review the rules before tapping Ready.",
					"Starting units exclude the MCV."},
			false, [&] { tick(); return lobby.Starting() || (!host && (!lobby.Connected || revision != lobby.Revision)); });
		if (picked == -1) continue;
		if (picked == 0 || picked == 1) return;
		if (picked == 2) { house = !house; continue; }
		if (!host) continue;
		if (picked == 3) { lobby.Set_Credits(10000); lobby.Set_Rules({}); continue; }
		if (picked == 20) { lobby.Set_Credits(credits >= 10000 ? 2500 : credits + 500); continue; }
		if (picked == 21) rules.Units = (rules.Units + 1) % 10;
		if (picked == 22) rules.Speed = (rules.Speed + 6) % 7;
		if (picked == 23) rules.Tech = rules.Tech % 10 + 1;
		if (picked == 24) {
			auto const index = std::find(std::begin(truce), std::end(truce), rules.TruceMinutes) - std::begin(truce);
			rules.TruceMinutes = truce[(index + 1) % std::size(truce)];
		}
		if (picked >= 100 && size_t(picked - 100) < std::size(toggles)) rules.Flags ^= toggles[picked - 100].Flag;
		if (!(rules.Flags & Rules::Bases) && rules.Units == 0) rules.Units = 1;
		lobby.Set_Rules(rules);
	}
}

bool Local_Network(Menu & menu, bool internet = false)
{
	Prepare_Side_Roster();
	RulesClass::Load_Art_INI();
	Session.Read_Scenario_Descriptions();
	std::vector<std::string> maps, names, sides;
	std::vector<int> capacities;
	for (int i = 0; i < Session.Scenarios.Count(); ++i) {
		std::string file = Session.Scenarios[i]->Get_Filename();
		if (file.size() < 64 && CCFileClass(file.c_str()).Is_Available() && RandomMapWaypointCount(i) >= 2) {
			maps.push_back(file); names.push_back(Session.Scenarios[i]->Description());
			capacities.push_back(std::min(8, RandomMapWaypointCount(i)));
		}
	}
	for (int i = 0; i < HouseTypes.Count(); ++i) {
		if (HouseTypes[i]->IsMultiplay) sides.emplace_back(HouseTypes[i]->Name());
	}
	auto campaignAvailable = [](std::string const & map) {
		auto const * file = AndroidLanProbe::Campaign_Scenario(map);
		return file && CCFileClass(file).Is_Available();
	};
	bool const gdiAvailable = campaignAvailable(AndroidLanProbe::CO_COMMANDERS_MAP);
	bool const nodAvailable = campaignAvailable(AndroidLanProbe::CO_COMMANDERS_NOD_MAP);
	if (maps.empty() || sides.empty()) { menu.Message("Local Wi-Fi", "No installed multiplayer maps or sides."); return false; }
	for (;;) {
		std::vector<Choice> networkChoices{{1, "Host Lobby", 150, 185, 340},
			{2, internet ? "Join by IP" : "Find LAN Hosts", 150, 230, 340}, {3, "Back", 220, 390, 200}};
		if (internet) {
			networkChoices.insert(networkChoices.end(), {{5, "Browse Public Rooms", 150, 275, 340},
				{6, "My Profile", 150, 320, 165}, {4, "Connection Help", 325, 320, 165}});
		} else {
			networkChoices.push_back({4, "Connection Help", 150, 275, 340});
		}
		int mode = menu.Show(internet ? "Internet Multiplayer" : "Local Wi-Fi", networkChoices,
			internet ? std::vector<std::string>{"Public rooms use the relay. No port forwarding needed.", "Join by IP requires direct network access.", "Use matching builds and game data."} :
			std::vector<std::string>{"LAN Match", "Everyone needs this build and the same Wi-Fi.", "Up to eight players, depending on the map."});
		if (mode == 6 && internet) { Public_Profile_Menu(menu); continue; }
		if ((mode == 5 || mode == 6) && !internet) continue;
		if (mode == 4) {
			if (!Android_Open_Connection_Help()) menu.Message("Connection Help", "Could not open help.");
			continue;
		}
		if (mode != 1 && mode != 2 && mode != 5) return false;
		std::string publicAddress;
		if (mode == 5) {
			publicAddress = Browse_Public_Rooms(menu);
			if (publicAddress.empty()) continue;
			mode = 2;
		}
		bool publicRoom = false;
		if (mode == 1 && internet) {
			int const visibility = menu.Show("Lobby Visibility", {{1, "Public", 150, 180, 340},
				{2, "Private", 150, 235, 340}, {3, "Back", 220, 390, 200}},
				{"Public rooms show the lobby name, map and player count."});
			if (visibility != 1 && visibility != 2) continue;
			publicRoom = visibility == 1;
		}
		Android_LAN_Reset();
		std::string roomId, ownerToken;
		bool const relayHost = publicRoom && Android_Has_Relay();
		bool const relayGuest = publicAddress.rfind("relay:", 0) == 0;
		std::shared_ptr<RelayConnection> relay;
		if (publicRoom) { roomId = Room_Token(32); ownerToken = Room_Token(64); }
		if (relayHost || relayGuest) {
			std::string const relayRoom = relayHost ? roomId : publicAddress.substr(6);
			std::string const joinKey = relayRoom + relayRoom;
			relay = Android_Open_Relay("", relayRoom, relayHost ? ownerToken : joinKey, joinKey, relayHost);
			auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(8);
			if (relay) menu.Show("Public Rooms", {{1, "Back", 220, 390, 200}}, {"Connecting to game relay..."}, false,
				[&] { return relay->Seat() != -1 || std::chrono::steady_clock::now() >= deadline; });
			if (!relay || !relay->Connected()) {
				menu.Message("Public Rooms", "Could not open the game relay.");
				continue;
			}
		}
		std::unique_ptr<SocketClass> socket;
		if (relay) socket = std::make_unique<RelaySocket>(relay, 0);
		else socket = Socket_Create_Platform_Socket();
		auto ownedProbe = std::make_unique<AndroidLanProbe>(std::move(socket));
		auto & probe = *ownedProbe;
		if (!probe.Open(mode == 1, std::random_device{}(), !internet)) { menu.Message("Local Wi-Fi", probe.Status.c_str()); continue; }
		if (relayGuest) {
			probe.Join_Peer(Relay_Address(0, AndroidLanProbe::PORT));
		} else if (!publicAddress.empty()) {
			if (!probe.Join_Address(publicAddress)) {
				menu.Message("Public Rooms", "This room returned an invalid address.");
				continue;
			}
		} else if (internet && mode == 2) {
			std::string address;
			bool joined = false;
			for (;;) {
				std::vector<Choice> keys;
				std::string const digits = "123456789.0";
				for (int i = 0; i < int(digits.size()); ++i)
					keys.push_back({200 + i, std::string(1, digits[i]), 160 + (i % 3) * 110, 130 + (i / 3) * 43, 100});
				keys.insert(keys.end(), {{20, "Delete", 110, 330, 130}, {21, "Connect", 255, 330, 130}, {22, "Back", 400, 330, 130}});
				int key = menu.Show("Host IPv4 address", keys, {address.empty() ? "Enter the host's public IPv4 address" : address});
				if (key >= 200 && key < 211 && address.size() < 15) address += digits[key - 200];
				else if (key == 20 && !address.empty()) address.pop_back();
				else if (key == 21) {
					if (probe.Join_Address(address)) { joined = true; break; }
					menu.Message("Invalid address", "Enter four numbers from 0 to 255, separated by dots.");
				} else if (key == 22 || key == 0) break;
			}
			if (!joined) continue;
		}
		size_t selected = 0, side = 0;
		std::string const guestName = mode == 1 ? "Host" : "Guest";
		std::string player = Android_Room_Request("PROFILE_SELECTED", "", "", "", "", 0, 0, 0);
		std::string profile = Android_Room_Request("PROFILE_ID", "", "", "", "", 0, 0, 0);
		if (player.empty() || player.front() == '!' || !probe.Set_Player(player, sides[side], profile)) {
			player = guestName;
			profile.clear();
			probe.Set_Player(player, sides[side]);
		}
		if (mode == 1) probe.Set_Map(maps[selected], std::random_device{}(), capacities[selected]);
		bool editing = false, wired = false, wireFailed = false, wireReady = false;
		std::vector<std::pair<std::string, std::string>> profileChoices;
		size_t profileOffset = 0;
		bool pickingSpawn = false;
		Lobby_Map_Preview preview;
		std::string hashedMap;
		uint32_t seenChat = 0;
		std::vector<uint32_t> wiredPeers;
		uint32_t wiredSeed = 0;
		std::future<std::string> listing;
		std::string listingStatus, lastListingState;
		uint64_t lastListing = 0;
		bool listed = false;
		auto closeListing = [&]() {
			if (!publicRoom) return;
			std::thread([pending = std::move(listing), listed, roomId, ownerToken]() mutable {
				if (pending.valid()) listed |= pending.get().empty();
				if (listed) Android_Room_Request("DELETE", roomId, ownerToken, "", "", 0, 0, 0);
			}).detach();
		};
		std::string saveWarning;
        auto tick = [&]() {
			auto now = std::chrono::steady_clock::now().time_since_epoch();
			uint64_t const ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
			probe.Tick(ms);
			auto const roster = probe.Roster();
			if (listing.valid() && listing.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
				auto status = listing.get();
				listed |= status.empty();
				listingStatus = status.empty() ? "Public room listed." : status.substr(1);
			}
			std::string const listingState = player + probe.Map + std::to_string(probe.Rules().Shared_AI()) + std::to_string(roster.size()) + std::to_string(probe.Capacity);
			uint64_t const refresh = listingState == lastListingState ? 30000 : 5000;
			if (publicRoom && !probe.Starting() && !listing.valid() && (lastListing == 0 || ms - lastListing >= refresh)) {
				lastListing = ms;
				lastListingState = listingState;
				listing = std::async(std::launch::async, [=, lobbyName = player, map = probe.Rules().Shared_AI() ? "Co-op - " + probe.Map : probe.Map,
					count = int(roster.size()), capacity = int(probe.Is_Co_Commanders() ? probe.Capacity : AndroidLanProbe::MAX_SEATS)] {
					return Android_Room_Request("PUT", roomId, ownerToken, lobbyName, map,
						AndroidLanProbe::PROTOCOL, count, capacity);
				});
			}
			std::vector<uint32_t> peers;
			for (auto const & seat : roster)
				if (seat.Slot != probe.Local_Slot()) peers.push_back(seat.Address.Get_IP());
			if (peers != wiredPeers || wiredSeed != probe.Seed) {
				Android_LAN_Reset();
				wiredPeers = std::move(peers); wiredSeed = probe.Seed;
				wired = wireFailed = wireReady = false;
			}
			if (!wiredPeers.empty() && !wired && !wireFailed && !probe.Map.empty()) {
				wired = Android_LAN_Open_Transport(probe, relay); wireFailed = !wired;
			}
			if (wired) wireReady = Android_LAN_Check_Transport(probe, ms);
			auto const * campaign = AndroidLanProbe::Campaign_Scenario(probe.Map);
			bool const mapFound = campaign ? campaignAvailable(probe.Map) : std::find(maps.begin(), maps.end(), probe.Map) != maps.end();
			bool const sideFound = std::all_of(roster.begin(), roster.end(), [&](auto const & seat) {
				return std::find(sides.begin(), sides.end(), seat.Info.Side) != sides.end();
			});
			std::string const previewFile = campaign ? campaign : probe.Map;
			if (preview.File != previewFile) preview.Load(previewFile);
			if (mapFound && hashedMap != probe.Map) {
				probe.Set_Content(Android_LAN_Content(probe.Map)); hashedMap = probe.Map;
			}
			bool const validSpawns = std::all_of(roster.begin(), roster.end(), [&](auto const & seat) {
				return seat.Info.Spawn < 0 || preview.Waypoints[seat.Info.Spawn] != 0;
			});
            if (!probe.Starting()) {
                saveWarning.clear();
                if(probe.Rules().Resuming()){
                    static uint64_t lastCheck=0;
                    static bool matched=false;
                    static std::string lastSeats;
                    auto state=std::to_string(probe.Seed)+"/"+std::to_string(probe.Revision);
                    for(auto const& p:roster)state+="/"+std::to_string(p.Slot)+"-"+std::to_string(p.Info.Colour);
                    if(ms-lastCheck>1500 || lastSeats!=state){
                        matched=Android_Commander_Matching_Save(probe);
                        lastCheck=ms;lastSeats=state;
                    }
                    if(!matched)saveWarning="Match the saved roster, colours and battle.";
                }
            }
            probe.Set_Available(mapFound && sideFound && validSpawns && wireReady && saveWarning.empty());
		};
		auto state = [&]() {
			std::string value = listingStatus + probe.Status + probe.Map + probe.Remote.Name + probe.Remote.Side + std::to_string(probe.ChatRevision);
			value += std::to_string(probe.Revision) + std::to_string(probe.Credits) + std::to_string(probe.Local.Ready) + std::to_string(probe.Remote.Ready)
				+ std::to_string(probe.Local.Available) + std::to_string(probe.Remote.Available) + std::to_string(probe.Both_Ready()) + std::to_string(probe.Starting())
				+ std::to_string(probe.Launch_Ready()) + std::to_string(probe.Content_Mismatch()) + std::to_string(probe.Compatible()) + std::to_string(wireReady);
			for (auto const & seat : probe.Roster())
				value += std::to_string(seat.Slot) + seat.Info.Name + seat.Info.Profile + seat.Info.Side + std::to_string(seat.Info.Ready)
					+ std::to_string(seat.Info.Team) + std::to_string(seat.Info.Colour) + std::to_string(seat.Info.Spawn);
			for (auto const & host : probe.Hosts) value += std::to_string(host.Address.Get_IP());
			return value;
		};
		for (;;) {
			tick();
			if (probe.Launch_Ready()) {
				closeListing();
				if (Android_LAN_Launch(std::move(ownedProbe))) return true;
				Android_LAN_Reset(); menu.Message("LAN launch failed", "Could not prepare the selected match."); return false;
			}
			std::vector<Choice> choices;
			std::vector<std::string> lines;
			auto const roster = probe.Roster();
			std::function<void(int)> decorate;
			bool const coCommanders = probe.Is_Co_Commanders();
            bool const sharedAI=probe.Rules().Shared_AI();
            std::string const aiName="Co-op Skirmish";
			auto const * campaignMission = AndroidLanProbe::Campaign_Mission(probe.Map);
			bool const nodMission = campaignMission && campaignMission->Nod;
			if (pickingSpawn && probe.Starting()) pickingSpawn = false;
			if (pickingSpawn) {
				lines = {probe.Local.Team == AndroidLanProbe::SPECTATOR ? "Spectators have no starting position." :
					"Choose a free position or leave it on Auto."};
				decorate = [&](int ox) { preview.Draw(Rect(110 + ox, 108, 249, 280), &probe); };
				for (size_t i = 0; i < preview.Waypoints.size(); ++i) {
					if (!preview.Waypoints[i]) continue;
					auto const occupant = std::find_if(roster.begin(), roster.end(), [&](auto const & seat) {
						return seat.Info.Spawn == int(i);
					});
					bool const mine = occupant != roster.end() && occupant->Slot == probe.Local_Slot();
					std::string label = Lobby_Text("Start ") + std::to_string(i + 1);
					if (occupant != roster.end()) label += mine ? Lobby_Text(" (You)") : occupant->Info.Team ? Lobby_Text(" (Team ") + Lobby_Team(occupant->Info.Team) + ")" : Lobby_Text(" (Taken)");
					choices.push_back({400 + int(i), label, 370, 108 + int(i) * 34, 160,
						probe.Local.Team != AndroidLanProbe::SPECTATOR &&
						(occupant == roster.end() || mine)});
				}
				choices.insert(choices.end(), {{16, probe.Local.Spawn < 0 ? "Auto (Selected)" : "Auto", 110, 402,
					200, probe.Local.Team != AndroidLanProbe::SPECTATOR}, {17, "Back", 330, 402, 200}});
			} else if (editing) {
				lines = {"Choose a saved profile or play as a guest."};
				for (size_t i = profileOffset; i < profileChoices.size() && i < profileOffset + 5; ++i)
					choices.push_back({200 + int(i), profileChoices[i].second, 110, 130 + int(i - profileOffset) * 40, 420});
				choices.insert(choices.end(), {{10, "Guest", 105, 360, 130},
					{11, "Next", 250, 360, 130, profileChoices.size() > 5}, {12, "Back", 395, 360, 130}});
			} else {
                lines = {probe.Rules().Resuming() ? "Resume battle - match original colours" : sharedAI ? "Co-op Skirmish - One shared base vs AI" : listingStatus.empty() ? probe.Status : listingStatus};
				if (probe.Connected) {
					lines.push_back(std::to_string(probe.Playing_Count()) + "/" + std::to_string(probe.Capacity) + Lobby_Text(" playing, ")
						+ std::to_string(roster.size() - probe.Playing_Count()) + Lobby_Text(" watching"));
					auto const waiting = std::find_if(roster.begin(), roster.end(), [&](auto const & seat) {
						return seat.Slot != probe.Local_Slot() && !seat.Info.Ready && !seat.Info.Name.empty();
					});
					lines.push_back(wireFailed ? "Cannot open gameplay port. Back and retry." :
						!wireReady ? "Checking gameplay connection..." :
						!saveWarning.empty() ? saveWarning :
                        !probe.Local.Available ? "Check map files, sides and starting positions." :
						probe.Content_Mismatch() ? "Game data differs. Use the same map and rules." :
						!probe.Compatible() ? "Waiting for players to check their game data." :
						!probe.Colours_Available() ? "Two players chose the same colour. Pick another." :
						!probe.Valid_Player_Count() ? "Choose a larger map or change who spectates." :
						!probe.Spawns_Available() ? "Two players picked the same start. Pick another." :
						probe.Starting() ? "Starting match - waiting for peer..." :
						probe.Both_Ready() ? "Everyone is ready. Host can start." :
						!probe.Local.Ready ? "Tap Ready when your setup is confirmed." :
						waiting != roster.end() ? Lobby_Text("Waiting for ") + waiting->Info.Name + Lobby_Text(" to ready up.") : "Waiting for lobby confirmation.");
				} else lines.push_back(Lobby_Text("Up to ") + std::to_string(probe.Capacity) + Lobby_Text(" players on this map."));
				choices = {{1, "Back", 110, 410, 80}, {9, "Connection Help", 385, 410, 145, !probe.Starting()}};
				if (mode == 1) choices.push_back({8, relayHost ? "Copy Code" : "Host IP", 195, 410, 85, !probe.Starting()});
				choices.push_back({18, seenChat != probe.ChatRevision && !probe.ChatMuted ? "Chat (New)" : "Lobby Chat", 285, 410, 95, probe.Connected && !probe.Starting()});
				if (!probe.Map.empty() && !coCommanders) {
					decorate = [&](int ox) { preview.Draw(Rect(400 + ox, 140, 130, 94), &probe); };
					choices.push_back({15, "Map Preview", 400, 236, 130, !probe.Starting()});
				}
				if (probe.Connected) {
					for (auto const & seat : roster) {
						auto const & info = seat.Info;
						std::string label = (info.Name.empty() ? "Connecting" : info.Name.substr(0, 15)) + (info.Ready ? " *" : "");
						if(coCommanders && probe.Rules().Assigned())label=info.Name.substr(0,6)+" "+probe.Rules().Duty_Name(probe.Rules().Duty(seat.Slot))+(info.Ready?" *":"");
                        else if (info.Team == AndroidLanProbe::SPECTATOR) label += Lobby_Text(" (Watch)");
						else if (info.Spawn >= 0) label += " #" + std::to_string(info.Spawn + 1);
						choices.push_back({300 + int(seat.Slot), label, 110 + int(seat.Slot % 2) * 145,
							140 + int(seat.Slot / 2) * 32, 140, !info.Profile.empty() && !probe.Starting()});
					}
				}
				if (mode == 1 || probe.Connected) {
					auto found = std::find(maps.begin(), maps.end(), probe.Map);
					std::string mapName = coCommanders && !sharedAI ? AndroidLanProbe::Campaign_Label(probe.Map) : found == maps.end() ? probe.Map : names[size_t(found - maps.begin())];
					if (campaignMission && campaignMission->Firestorm) mapName = "FS " + mapName;
					choices.insert(choices.end(), {{2, "Profile: " + player, 110, 274, 205, !probe.Starting()},
						{3, sharedAI ? "Shared: "+(mode==1?probe.Local.Side:probe.Remote.Side) : coCommanders ? (nodMission ? "Side: Shared Nod" : "Side: Shared GDI") : "Side: " + sides[side], 325, 274, 205, !probe.Starting() && (!coCommanders || (sharedAI && mode==1))},
						{13, sharedAI ? aiName : coCommanders ? "Team: Co-Commanders" : "Team: " + Lobby_Team(probe.Local.Team), 110, 308, 205, !probe.Starting() && !coCommanders},
						{14, std::string("Colour: ") + Lobby_Colours[probe.Local.Colour], 325, 308, 205, !probe.Starting()},
						{4, coCommanders ? mapName : "Map: " + mapName.substr(0, 14), 110, 342, 160, mode == 1 && !probe.Starting()},
						{19, "Multiplayer Modes", 278, 342, 147, !probe.Starting()},
						{7, "Game Rules", 433, 342, 97, !probe.Starting()},
						{5, probe.Local.Ready ? "Not Ready" : "Ready", 110, 376, 200, probe.Connected && probe.Local.Available && probe.Compatible() && probe.Colours_Available() && !probe.Starting()},
						{6, "Start Game", 330, 376, 200, mode == 1 && probe.Both_Ready() && !probe.Starting()}});
				} else for (size_t i = 0; i < probe.Hosts.size(); ++i)
					choices.push_back({100 + int(i), Lobby_Text("Join ") + std::string(probe.Hosts[i].Address.As_String()), 130, 155 + int(i) * 43, 380});
			}
			std::string before = state();
			int result = menu.Show(pickingSpawn ? "Starting Positions" : editing ? "Choose Profile" : internet ? "Internet Lobby" : "LAN Match",
				choices, lines, false, [&]() { tick(); return probe.Launch_Ready() || (!editing && before != state()); },
				false, decorate);
			if (pickingSpawn) {
				if (result == 0 || result == 17) pickingSpawn = false;
				else if (result == 16 || (result >= 400 && result < 400 + int(preview.Waypoints.size()))) {
					int const spot = result == 16 ? -1 : result - 400;
					if (spot < 0 || preview.Waypoints[spot]) probe.Set_Spawn(spot);
				}
			} else if (editing) {
				if (result == 11) {
					profileOffset = profileOffset + 5 < profileChoices.size() ? profileOffset + 5 : 0;
				} else if (result == 10 || (result >= 200 && size_t(result - 200) < profileChoices.size())) {
					auto const id = result == 10 ? std::string() : profileChoices[result - 200].first;
					auto const error = Android_Room_Request("PROFILE_SELECT", "", "", id, "", 0, 0, 0);
					if (error.empty()) {
						player = result == 10 ? guestName : profileChoices[result - 200].second;
						profile = id;
						probe.Set_Player(player, sides[side], profile);
						editing = false;
					} else {
						menu.Message("Choose Profile", error.c_str() + 1);
					}
				} else if (result == 12 || result == 0) editing = false;
			} else if (result == 0 || result == 1) { closeListing(); Android_LAN_Reset(); break; }
			else if (result == 9) {
				if (!Android_Open_Connection_Help()) menu.Message("Connection Help", "Could not open help.");
			}
			else if (result == 8) {
				if (relayHost) {
					Android_Room_Request("CHAT_COPY_ROOM", "", "", roomId, "", 0, 0, 0);
					menu.Show("Room Code", {{1, "Back", 220, 395, 200}},
						{"Room code copied.", roomId}, false, [&] { tick(); return probe.Starting(); });
				} else if (!Android_Open_Host_Address()) menu.Message("Host IP", "Could not open address details.");
			}
			else if (result == 2) {
				profileChoices.clear();
				profileOffset = 0;
				std::istringstream input(Android_Room_Request("PROFILE_LIST", "", "", "", "", 0, 0, 0));
				std::string line;
				while (std::getline(input, line)) {
					auto const split = line.find('\t');
					if (split != std::string::npos)
						profileChoices.emplace_back(line.substr(0, split), line.substr(split + 1));
				}
				editing = true;
			}
			else if (result >= 300 && result < 300 + int(AndroidLanProbe::MAX_SEATS)) {
				auto seat = std::find_if(roster.begin(), roster.end(), [&](auto const & item) {
					return item.Slot == size_t(result - 300);
				});
				if (seat != roster.end() && !seat->Info.Profile.empty())
					Lobby_Profile(menu, seat->Info.Profile, tick, [&] { return probe.Starting(); });
			}
			else if (result == 3) { side = (side + 1) % sides.size(); probe.Set_Player(player, sides[side], profile); }
			else if (result == 18) {
				Lobby_Chat(menu, probe, tick);
				seenChat = probe.ChatRevision;
			}
			else if (result == 15) pickingSpawn = true;
			else if (result == 13) {
				probe.Set_Team_Colour((probe.Local.Team + 1) % (AndroidLanProbe::SPECTATOR + 1), probe.Local.Colour);
			} else if (result == 14) {
				auto const roster = probe.Roster();
				unsigned char colour = probe.Local.Colour;
				do {
					colour = (colour + 1) % Lobby_Colours.size();
				} while (colour != AndroidLanProbe::AUTO_COLOUR && std::any_of(roster.begin(), roster.end(), [&](auto const & seat) {
					return seat.Slot != probe.Local_Slot() && seat.Info.Colour == colour;
				}));
				probe.Set_Team_Colour(probe.Local.Team, colour);
			}
			else if (result == 19) {
				int const chosen = menu.Show("Multiplayer Modes", {
					{1, "Classic VS", 150, 185, 340, mode == 1},
					{2, "Co-Commander", 150, 230, 340, mode == 1 && (gdiAvailable || nodAvailable)},
                    {5, "Co-op Skirmish", 150, 275, 340, mode==1},
					{3, "Back", 220, 390, 200}},
					{sharedAI ? "Current mode: Co-op Skirmish" : coCommanders ? "Current mode: Co-Commander" : "Current mode: Classic VS",
						mode == 1 ? "Co-Commander: campaign missions for 2-4 players." : "The host chooses the mode."},
					false, [&]() { tick(); return probe.Starting(); });
                if(chosen==5 && mode==1){
                    if(probe.Roster().size()>4 || probe.Playing_Count()!=probe.Roster().size()){
                        menu.Message("Co-op","Use up to four commanders without spectators.");continue;
                    }
                    if(!probe.Set_Map(maps[selected],std::random_device{}(),4))continue;
                    AndroidLanProbe::MatchRules preset;
                    preset.Flags &= ~AndroidLanProbe::MatchRules::Alliances;
                    preset.Flags |= AndroidLanProbe::MatchRules::CoopSkirmish;
                    probe.Set_Credits(10000);
                    probe.Set_Rules(preset);
                } else if (chosen == 2 && (!coCommanders || sharedAI) && !probe.Set_Map(gdiAvailable ? AndroidLanProbe::CO_COMMANDERS_MAP : AndroidLanProbe::CO_COMMANDERS_NOD_MAP, std::random_device{}(), 2)) {
					menu.Message("Co-Commander", "Co-Commander supports up to four players without spectators.");
				} else if (chosen == 1 && coCommanders) {
					if(probe.Set_Map(maps[selected], std::random_device{}(), capacities[selected]) && sharedAI)probe.Set_Rules({});
				}
			}
			else if (result == 4 && mode == 1 && coCommanders && !sharedAI) {
				auto const starting = [&]() { tick(); return probe.Starting(); };
				while (!probe.Starting()) {
					bool const firestormInstalled = Addon_Installed(ADDON_FIRESTORM);
					auto checkpoint=Android_Commander_Checkpoint();
                    int const faction = menu.Show("Select Campaign", {{1, "Tiberian Sun - GDI", 150, 116, 340},
						{2, "Tiberian Sun - Nod", 150, 160, 340},
						{3, "Firestorm - GDI", 150, 204, 340, firestormInstalled},
						{4, "Firestorm - Nod", 150, 248, 340, firestormInstalled},
                        {7,"Resume saved battle",110,292,420,Android_Commander_Resume_Setup(nullptr)},
						{6,checkpoint.empty()?std::string("No checkpoint"):std::string("Restart - ")+AndroidLanProbe::Campaign_Label(checkpoint),110,338,420,!checkpoint.empty()},
                        {5, "Back", 220, 390, 200}}, {"Resume requires matching saves on all devices."}, false, starting);
                    if(faction==7){
                        if(!Android_Commander_Resume_Setup(&probe))menu.Message("Battle","Could not open the local save.");
                        break;
                    }
                    if(faction==6 && !checkpoint.empty()){
                        if(campaignAvailable(checkpoint))probe.Set_Map(checkpoint,std::random_device{}(),4);
                        else menu.Message("Checkpoint","Mission data is missing.");
                        break;
                    }
                    if (faction < 1 || faction > 4) break;
					bool const firestorm = faction >= 3;
					bool const nod = faction % 2 == 0;
					std::vector<std::string> missions;
					for (auto const & mission : AndroidLanProbe::CampaignMissions) {
						if (mission.Nod == nod && mission.Firestorm == firestorm) missions.emplace_back(mission.Id);
					}
					std::string const title = std::string(firestorm ? "Firestorm - " : "Tiberian Sun - ") + (nod ? "Nod" : "GDI");
					auto const mission = Select_Campaign_Mission(menu, title.c_str(), missions, probe.Map, starting);
					if (mission.empty()) continue;
					if (probe.Map != mission || probe.Rules().Resuming()) probe.Set_Map(mission, std::random_device{}(), 2);
					break;
				}
			}
			else if (result == 4 && mode == 1) {
				constexpr size_t pageSize = 5;
				constexpr int firstMapChoice = 1000;
				size_t page = selected / pageSize;
				while (!probe.Starting()) {
					std::vector<Choice> mapChoices;
					for (size_t i = page * pageSize; i < maps.size() && i < (page + 1) * pageSize; ++i) {
						std::string const label = (i == selected ? "* " : "") + names[i].substr(0, 36);
						mapChoices.push_back({firstMapChoice + int(i), label, 110, 115 + int(i % pageSize) * 44,
							420, size_t(capacities[i]) >= (sharedAI?2:probe.Playing_Count())});
					}
					mapChoices.insert(mapChoices.end(), {{1, "Previous", 110, 390, 125, page > 0},
						{2, "Next", 257, 390, 125, (page + 1) * pageSize < maps.size()}, {3, "Back", 405, 390, 125}});
					int const choice = menu.Show("Select Multiplayer Map", mapChoices,
						{Lobby_Text("Page ") + std::to_string(page + 1) + Lobby_Text(" of ") + std::to_string((maps.size() + pageSize - 1) / pageSize)},
						false, [&]() { tick(); return probe.Starting(); });
					if (choice == 1 && page > 0) { --page; continue; }
					if (choice == 2 && (page + 1) * pageSize < maps.size()) { ++page; continue; }
					if (choice >= firstMapChoice) {
						size_t const index = choice - firstMapChoice;
						if (index < maps.size() && index != selected
							&& probe.Set_Map(maps[index], std::random_device{}(), sharedAI?4:capacities[index])) selected = index;
					}
					break;
				}
			}
			else if (result == 7) Lobby_Game_Rules(menu, probe, tick);
			else if (result == 5) probe.Set_Ready(!probe.Local.Ready);
			else if (result == 6) probe.Request_Start();
			else if (result >= 100 && result < 105) probe.Join(result - 100);
		}
	}
}


std::vector<std::string> Wrap(std::string text, size_t width = 49)
{
	FontClass const * font = Android_Russian_Game() ? Font_From_TPF(TPF_BUTTON) : nullptr;
	std::replace(text.begin(), text.end(), '@', '\n');
	std::istringstream paragraphs(text);
	std::vector<std::string> lines;
	std::string paragraph;
	while (std::getline(paragraphs, paragraph)) {
		std::istringstream words(paragraph);
		std::string word, line;
		while (words >> word) {
			if (!line.empty() && (font ? font->String_Pixel_Width((line + " " + word).c_str()) > 412
				: line.size() + word.size() + 1 > width)) {
				lines.push_back(line);
				line.clear();
			}
			if (!line.empty()) line += ' ';
			line += word;
		}
		lines.push_back(line);
	}
	return lines;
}

void Briefing(Menu & menu)
{
	std::string text = Scen->BriefingText;
	char filename[32] = "MISSION.INI";
	if (Scen->RequiredAddOn > ADDON_BASE_GAME) snprintf(filename, sizeof(filename), "MISSION%d.INI", Scen->RequiredAddOn);
	CCFileClass file(filename);
	CCINIClass ini;
	char voiceover[256] = {};
	if (ini.Load(file, false)) {
		char const * mission = Android_Mission_Text_Section(ini, Scen->ScenarioName);
		ini.Get_String(mission, "VoiceOver", "", voiceover, sizeof(voiceover));
		if (text.empty() || Android_Russian_Game()) {
			char section[256] = {}, briefing[8192] = {};
			ini.Get_String(mission, "Briefing", "", section, sizeof(section));
			if (section[0]) ini.Get_TextBlock(section, briefing, sizeof(briefing));
			if (briefing[0]) text = briefing;
		}
	}
	std::string narration_file = voiceover;
	if (Android_Russian_Game() && !narration_file.empty() && !CCFileClass(voiceover).Is_Available()) {
		// The importer flattens assets and stores their names in uppercase.
		narration_file = Data_Basename(voiceover);
		for (char & ch : narration_file) if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
	}
	AudioHandle const narration = !narration_file.empty()
		? AudioEngine.Open_Stream(narration_file.c_str(), AUDIO_GROUP_SPEECH, 1.0f, false) : AudioHandle();
	if (text.empty()) text = Menu_Label("No briefing text is available for this mission.");
	auto lines = Wrap(text);
	size_t page = 0;
	for (;;) {
		size_t const end = std::min(page + 14, lines.size());
		int const result = menu.Show("Restate Briefing", {{1, "Previous", 110, 390, 125, page != 0},
			{2, "Next", 255, 390, 125, end < lines.size()}, {3, "Options Menu", 400, 390, 130}},
			std::vector<std::string>(lines.begin() + page, lines.begin() + end), false, {}, false, {});
		if (result == 1) page -= 14;
		else if (result == 2) page += 14;
		else { AudioEngine.Stop_Stream(narration); return; }
	}
}

struct SaveEntry {
	std::string Filename, Description;
	std::filesystem::file_time_type Time;
	bool Valid;
};

std::vector<SaveEntry> Saves()
{
	std::vector<SaveEntry> result;
	std::error_code error;
	std::filesystem::directory_iterator it(std::filesystem::path(Saved_Game_Name("")).parent_path(), error), end;
	for (; !error && it != end; it.increment(error)) {
		if (!it->is_regular_file(error)) continue;
		std::string extension = it->path().extension().string();
		if (strcasecmp(extension.c_str(), ".sav") != 0) continue;
		std::string filename = it->path().filename().string();
		SaveVersionInfo info;
		bool const readable = Get_Savefile_Info(filename.c_str(), &info);
		bool const valid = readable && info.Get_Internal_Version() == int(ExpectedGameVersion)
			&& (info.Get_Game_Type() == GAME_NORMAL || info.Get_Game_Type() == GAME_SKIRMISH);
		result.push_back({filename, readable ? info.Get_Scenario_Description() : Menu_Label("Unreadable save"), it->last_write_time(error), valid});
	}
	std::sort(result.begin(), result.end(), [](SaveEntry const & a, SaveEntry const & b) { return a.Time > b.Time; });
	return result;
}

bool Enter_Save_Name(Menu & menu, std::string & name)
{
	bool const russian_available = Android_Russian_Game();
	size_t length = 0;
	if (russian_available) {
		char const * text = name.c_str();
		for (; *text && length < 32; ++length) UTF8::Decode(text);
		name.resize(text - name.c_str());
	} else {
		name = Shorten_Label(name, 32);
		length = name.size();
	}
	bool cyrillic = russian_available;
	bool lower = false;
	for (;;) {
		std::vector<std::string> keys;
		if (cyrillic) {
			char32_t const first = lower ? 0x0430 : 0x0410;
			for (char32_t index = 0; index < 32; ++index) {
				char utf8[UTF8::MAX_SEQUENCE];
				int size = UTF8::Encode(first + index, utf8);
				keys.emplace_back(utf8, size);
				if (index == 5) { // Place Yo after Ye in both cases.
					size = UTF8::Encode(lower ? 0x0451 : 0x0401, utf8);
					keys.emplace_back(utf8, size);
				}
			}
		} else {
			std::string_view const latin = lower ? "abcdefghijklmnopqrstuvwxyz0123456789" : "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
			for (char key : latin) keys.emplace_back(1, key);
		}
		std::vector<Choice> choices;
		for (int i = 0; i < int(keys.size()); ++i)
			choices.push_back({200 + i, keys[i], 110 + (i % 9) * 47, 130 + (i / 9) * 40, 42});
		bool const valid = name.find_first_not_of(' ') != std::string::npos;
		char const * case_label = cyrillic ? (lower ? "Uppercase" : "Lowercase") : (lower ? "ABC" : "abc");
		int const step = russian_available ? 84 : 105;
		choices.insert(choices.end(), {{1, "Space", 110, 300, step - 5}, {2, "Delete", 110 + step, 300, step - 5},
			{3, "Clear", 110 + 2 * step, 300, step - 5}, {4, case_label, 110 + 3 * step, 300, step - 5},
			{5, "Save", 150, 370, 150, valid}, {6, "Cancel", 340, 370, 150}});
		if (russian_available)
			choices.push_back({7, cyrillic ? "Latin Keys" : "Russian Keys", 110 + 4 * step, 300, step - 5});
		int const result = menu.Show("Name Your Save", choices, {name, Menu_Label("Up to 32 characters")}, false, {}, false, {});
		if (result >= 200 && result < 200 + int(keys.size())) {
			if (length < 32) { name += keys[result - 200]; ++length; }
		}
		else if (result == 1 && length < 32) { name += ' '; ++length; }
		else if (result == 2 && !name.empty()) {
			size_t const removed = name.data() + name.size() - UTF8::Previous(name.data(), name.data() + name.size());
			name.resize(name.size() - removed);
			length -= russian_available ? 1 : removed;
		}
		else if (result == 3) { name.clear(); length = 0; }
		else if (result == 4) lower = !lower;
		else if (result == 7) cyrillic = !cyrillic;
		else if (result == 5 && valid) {
			name = name.substr(name.find_first_not_of(' '));
			name.erase(name.find_last_not_of(' ') + 1);
			return true;
		} else if (result == 0 || result == 6) return false;
	}
}

// A load can replace the engine surfaces; callers must not restore an old surface pointer.
bool Save_Menu(Menu & menu, int mode)
{
	size_t page = 0;
	for (;;) {
		auto saves = Saves();
		if (page >= saves.size()) page = 0;
		std::vector<Choice> choices;
		if (mode == 1) choices.push_back({1, "Create New Save", 130, 88, 380});
		for (size_t i = page; i < std::min(page + 5, saves.size()); ++i) {
			std::string const file_label = "  [" + saves[i].Filename + "]";
			std::string const label = Android_Russian_Game() && file_label.size() < 40
				? Shorten_Label(saves[i].Description, 43 - file_label.size(), "...") + file_label
				: Shorten_Label(saves[i].Description + file_label, 43, "...");
			choices.push_back({100 + int(i - page), label, 110, 130 + int(i - page) * 44, 420, mode != 2 || saves[i].Valid});
		}
		choices.push_back({2, "Previous", 110, 390, 125, page != 0});
		choices.push_back({3, "Next", 255, 390, 125, page + 5 < saves.size()});
		choices.push_back({4, "Options Menu", 400, 390, 130});
		int const selected = menu.Show(mode == 1 ? "Save Game" : mode == 2 ? "Load Game" : "Delete Game", choices,
			saves.empty() && mode != 1 ? std::vector<std::string>{"No saved games found."} : std::vector<std::string>{});
		if (selected == 0 || selected == 4) return false;
		if (selected == 2) { page -= 5; continue; }
		if (selected == 3) { page += 5; continue; }
		std::string filename;
		if (selected == 1) {
			for (unsigned slot = 1; slot != 100000; ++slot) {
				char name[32];
				snprintf(name, sizeof(name), "ANDROID%05u.SAV", slot);
				std::error_code error;
				if (!std::filesystem::exists(Saved_Game_Name(name), error) && !error) { filename = name; break; }
			}
			if (filename.empty()) { menu.Message("Save failed", "No free save filename is available."); continue; }
		} else {
			filename = saves[page + selected - 100].Filename;
			if (!menu.Confirm(mode == 1 ? "Overwrite this save?" : mode == 2 ? "Load this save?" : "Delete this save?", filename.c_str())) continue;
		}
		if (mode == 1) {
			std::string name = selected == 1 ? Scen->Description : saves[page + selected - 100].Description;
			if (!Enter_Save_Name(menu, name)) continue;
			bool const saved = SaveManager.Request_Save_Game(filename.c_str(), name.c_str(), true, SaveManagerClass::NoticeType::Requested);
			menu.Message(saved ? "Game saved" : "Save failed", name.c_str(), false);
		} else if (mode == 2) {
			ScenarioActive = false;
      TacticalActive = false;
      if (Load_Game(filename.c_str())) return true;
			menu.Message("Load failed", "This save could not be loaded.");
		} else {
			std::error_code error;
			bool const removed = std::filesystem::remove(Saved_Game_Name(filename.c_str()), error);
			menu.Message(removed && !error ? "Save deleted" : "Delete failed", filename.c_str());
		}
	}
}

std::string Toggle(char const * name, bool enabled)
{
	return Parameter_Label(name, Android_Russian_Game() ? Menu_Label(enabled ? "On" : "Off") : (enabled ? "On" : "Off"));
}

void Music(Menu & menu)
{
	std::vector<int> tracks;
	for (int i = 0; i < Theme.Max_Themes(); ++i) if (Theme.Is_Allowed(ThemeType(i))) tracks.push_back(i);
	size_t page = 0;
	for (;;) {
		std::vector<Choice> choices;
		for (size_t i = page; i < std::min(page + 6, tracks.size()); ++i)
			choices.push_back({100 + int(i - page), Theme.Full_Name(ThemeType(tracks[i])), 130, 85 + int(i - page) * 42, 380});
		choices.insert(choices.end(), {{1, "Previous", 110, 348, 125, page > 0}, {2, "Next", 255, 348, 125, page + 6 < tracks.size()},
			{3, "Stop Music", 400, 348, 130}, {4, "Back", 220, 396, 200}});
		int const result = menu.Show("Music Tracks", choices);
		if (result == 1) page -= 6;
		else if (result == 2) page += 6;
		else if (result == 3) Theme.Stop();
		else if (result >= 100) Theme.Queue_Song(ThemeType(tracks[page + result - 100]));
		else return;
	}
}

void Sound(Menu & menu)
{
	for (;;) {
		std::vector<Choice> choices;
		float const volumes[] = {Options.ScoreVolume, Options.SoundVolume, Options.VoiceVolume};
		char const * names[] = {"Music", "Sound Effects", "Voice"};
		for (int i = 0; i < 3; ++i) {
			choices.push_back({10 + i * 2, "-", 115, 90 + i * 48, 42});
			choices.push_back({30 + i, Parameter_Label(names[i], std::to_string(int(volumes[i] * 100 + 0.5f)) + "%"), 170, 90 + i * 48, 300, false});
			choices.push_back({11 + i * 2, "+", 483, 90 + i * 48, 42});
		}
		choices.insert(choices.end(), {{1, Toggle("Shuffle", Options.IsScoreShuffle), 115, 240, 195},
			{2, Toggle("Repeat", Options.IsScoreRepeat), 330, 240, 195}, {3, "Music Tracks", 190, 295, 260}, {4, "Game Controls", 190, 395, 260}});
		int const result = menu.Show("Sound", choices);
		if (result == 1) Options.Set_Shuffle(!Options.IsScoreShuffle);
		else if (result == 2) Options.Set_Repeat(!Options.IsScoreRepeat);
		else if (result == 3) Music(menu);
		else if (result >= 10 && result <= 15) {
			int const index = (result - 10) / 2;
			float const value = std::clamp(volumes[index] + ((result & 1) ? 0.1f : -0.1f), 0.0f, 1.0f);
			if (index == 0) Options.Set_Score_Volume(value, false);
			if (index == 1) Options.Set_Sound_Volume(value, false);
			if (index == 2) Options.Set_Voice_Volume(value, false);
		} else { Options.Save_Settings(); return; }
	}
}

int Pick_Key(Menu & menu)
{
	int page = 0, modifiers = 0;
	for (;;) {
		std::vector<Choice> choices;
		std::string const keys = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
		for (int i = 0; i < 18; ++i) {
			int const key = page == 0 ? keys[i] : page == 1 ? keys[18 + i] : i < 12 ? VK_F1 + i : i < 16 ? (i == 12 ? VK_UP : i == 13 ? VK_DOWN : i == 14 ? VK_LEFT : VK_RIGHT) : 0;
			if (!key) continue;
			std::string label = page != 2 ? std::string(1, char(key)) : i < 12 ? "F" + std::to_string(i + 1) : i == 12 ? "Up" : i == 13 ? "Down" : i == 14 ? "Left" : "Right";
			choices.push_back({key + 100, label, 115 + (i % 6) * 69, 125 + (i / 6) * 45, 62});
		}
		choices.insert(choices.end(), {{1, Toggle("Shift", modifiers & KN_SHIFT_BIT), 115, 80, 130},
			{2, Toggle("Ctrl", modifiers & KN_CTRL_BIT), 255, 80, 130}, {3, Toggle("Alt", modifiers & KN_ALT_BIT), 395, 80, 130},
			{4, "More Keys", 115, 300, 195}, {5, "Unassign", 330, 300, 195}, {6, "Cancel", 220, 395, 200}});
		int const result = menu.Show("Choose Keyboard Shortcut", choices);
		if (result == 1) modifiers ^= KN_SHIFT_BIT;
		else if (result == 2) modifiers ^= KN_CTRL_BIT;
		else if (result == 3) modifiers ^= KN_ALT_BIT;
		else if (result == 4) page = (page + 1) % 3;
		else if (result == 5) return 0;
		else if (result >= 100) return (result - 100) | modifiers;
		else return -1;
	}
}

std::string Android_Key_Name(int key)
{
        if (!key) return Menu_Label("Unassigned");

        std::string text;
        if (key & KN_ALT_BIT) text += "Alt+";
        if (key & KN_CTRL_BIT) text += "Ctrl+";
        if (key & KN_SHIFT_BIT) text += "Shift+";

        int const base = key & 0xFF;
        if ((base >= 'A' && base <= 'Z') || (base >= '0' && base <= '9')) {
                text += char(base);
        } else if (base >= VK_F1 && base <= VK_F12) {
                text += "F" + std::to_string(base - VK_F1 + 1);
        } else if (base == VK_UP) text += Menu_Label("Up");
        else if (base == VK_DOWN) text += Menu_Label("Down");
        else if (base == VK_LEFT) text += Menu_Label("Left");
        else if (base == VK_RIGHT) text += Menu_Label("Right");
        else {
                text += "?";
        }

        return text;
}

std::string Command_Key_Name(CommandClass const * command)
{
        for (int i = 0; i < HotkeyCommands.Count(); ++i) {
                if (HotkeyCommands.Fetch_By_Position(i) == command) {
                        return Android_Key_Name(HotkeyCommands.Fetch_ID_By_Position(i));
                }
        }
        return Menu_Label("Unassigned");
}
void Keyboard_Menu(Menu & menu)
{
	int page = 0;
	for (;;) {
		std::vector<Choice> choices;
		for (int i = page; i < std::min(page + 6, AllCommands.Count()); ++i) {
			std::string label = AllCommands[i]->Get_Display_Name();
			choices.push_back({100 + i - page, Shorten_Label(label, 44, "..."), 110, 90 + (i - page) * 43, 420});
		}
		choices.insert(choices.end(), {{1, "Previous", 110, 360, 125, page > 0}, {2, "Next", 255, 360, 125, page + 6 < AllCommands.Count()},
			{3, "Game Controls", 400, 360, 130}});
		int const result = menu.Show("Keyboard Commands", choices);
		if (result == 1) page -= 6;
		else if (result == 2) page += 6;
		else if (result >= 100) {
			CommandClass const * command = AllCommands[page + result - 100];
			int const key = Pick_Key(menu);
			if (key < 0) continue;
			if (key && HotkeyCommands.Is_Present(key) && HotkeyCommands[key] != command
				&& !menu.Confirm("Replace existing shortcut?", HotkeyCommands[key]->Get_Display_Name())) continue;
			for (int i = HotkeyCommands.Count() - 1; i >= 0; --i)
				if (HotkeyCommands.Fetch_By_Position(i) == command) HotkeyCommands.Remove_Index(HotkeyCommands.Fetch_ID_By_Position(i));
			if (key) { HotkeyCommands.Remove_Index(key); HotkeyCommands.Add_Index(key, command); }
			CCINIClass ini;
			for (int i = 0; i < HotkeyCommands.Count(); ++i)
				ini.Put_Int("Hotkey", HotkeyCommands.Fetch_By_Position(i)->Get_Unique_Name(), HotkeyCommands.Fetch_ID_By_Position(i));
			CCFileClass file("KEYBOARD.INI");
			if (!ini.Save(file, false)) menu.Message("Keyboard", "Could not save keyboard settings.");
		} else return;
	}
}

void Touch_Controls_Guide(Menu & menu)
{
        for (;;) {
                int const result = menu.Show("Controls Guide", {
                        {1, "Modern Touch", 110, 150, 420},
                        {2, "Original Touch (disabled)", 110, 205, 420, false},
                        {4, "Mouse + Keyboard", 110, 260, 420},
                        {5, "Shortcuts and Placement", 110, 315, 420},
                        {3, "Back", 220, 390, 200}},
                        {"Choose a control scheme to see how it works."});

                if (result == 1) {
                        menu.Show("Modern Touch", {
                                {1, "Back", 220, 414, 200}},
                                {"Tap unit: Select",
                                 "Tap ground: Move (after tap interval)",
                                 "Tap enemy: Attack",
                                 AndroidControls.SwapDragGestures.load() ? "Hold + drag: Pan camera" : "Drag, then release: Box-select units",
                                 "Double-tap unit: Select same type",
                                 AndroidControls.SwapDragGestures.load() ? "Second tap + drag: Box-select units" : "Second tap + drag: Pan camera",
                                 "Pinch: Zoom battlefield",
                                 "Two-finger tap: Right click",
                                 "Keep still; lift both within 0.25 sec",
                                 "Swipe up or down to scroll production",
                                 "Hold an icon 0.5s and release to pause",
                                 "Hold again to cancel, tap to resume",
                                 "Two-finger tap also pauses or cancels",
                                 "Hold ground 0.5 sec, release:",
                                 "Attack-move (without dragging)"});
                } else if (result == 5) {
                        menu.Show("Shortcuts and Placement", {{1, "Back", 220, 390, 200}}, {
                                "Groups +: open the group panel",
                                "Tap group to recall; hold to assign",
                                "Base: centre the camera on your base",
                                "Split puts Orders left and Groups right.",
                                "To move the panels, open Touch Controls",
                                "during a match and choose Customize Shortcuts.",
                                "Choose Move Panels, return to the battlefield,",
                                "drag each panel, then tap Done.",
                                "Confirm Placement: tap or drag a building",
                                "preview. Tap that tile again or use Place."});
                } else if (result == 4) {
                        menu.Show("Mouse + Keyboard", {
                                {1, "Back", 220, 390, 200}},
                                {"USB or Bluetooth mouse and keyboard",
                                 "Left click: Select or give orders",
                                 "Left drag: Select units in a box",
                                 "Right click: Cancel / deselect",
                                 "Mouse wheel: Zoom battlefield",
                                 "Move cursor to edge: Scroll, if enabled",
                                 "Keyboard: Standard game shortcuts",
                                 "Shift / Ctrl / Alt combinations work",
                                 "View or change bindings in Keyboard",
                                 "Text entry uses the US keyboard layout",
                                 "Touch controls remain available"});
                } else if (result == 2) {
                        menu.Show("Original Touch", {
                                {1, "Back", 220, 390, 200}},
                                {"Touch: Left click",
                                 "Touch + drag: Left-click drag",
                                 "Double-tap: Right click",
                                 "Uses the original mouse-style controls."});
                } else {
                        return;
                }
        }
}

void Custom_Resolution(Menu & menu)
{
    Keyboard->Clear();
    int w, h; Android_Video_Pending_Resolution(w, h);
    std::string values[] = {std::to_string(w), std::to_string(h)};
    int field = 0; bool replace = true;
    for (;;) {
        std::vector<Choice> choices = {
            {10, Parameter_Label("Width", field == 0 ? "[" + values[0] + "]" : values[0]), 110, 126, 205},
            {11, Parameter_Label("Height", field == 1 ? "[" + values[1] + "]" : values[1]), 325, 126, 205}};
        std::string const digits = "1234567890";
        for (int i = 0; i < int(digits.size()); ++i)
            choices.push_back({100 + digits[i] - '0', std::string(1, digits[i]), 160 + (i % 3) * 110, 170 + (i / 3) * 44, 100});
        choices.insert(choices.end(), {{12, "Delete", 110, 350, 125}, {13, "Save", 255, 350, 125}, {14, "Cancel", 400, 350, 130}});
        int const result = menu.Show("Custom Resolution", choices,
            {"Choose a field; tap digits or type on your keyboard.", "Landscape, minimum 640 x 480. Restart to apply."}, false, {}, true);
        if (result >= 100 && result <= 109) {
            if (replace) { values[field].clear(); replace = false; }
            if (values[field].size() < 4) values[field] += char('0' + result - 100);
        } else if (result == 10 || result == 11 || result == 15) { field = result == 15 ? 1 - field : result - 10; replace = true; }
        else if (result == 12) { if (!values[field].empty()) values[field].pop_back(); replace = false; }
        else if (result == 13) {
            if (Android_Video_Save_Custom_Resolution(std::atoi(values[0].c_str()), std::atoi(values[1].c_str()))) return;
            menu.Message("Display", "Use landscape 640x480 to 3840x2400, up to 8.3M pixels. Storage must be writable.");
        } else return;
    }
}

void Common_Resolutions(Menu & menu)
{
    static int const sizes[][2] = {{800,480},{800,600},{960,540},{1024,576},{1024,600},{1024,768},{1280,720},{1280,800},
        {1600,720},{1600,900},{1920,1080},{1920,1200},{2048,1536},{2400,1080},{2560,1440},{2560,1600},{3840,2160}};
    int page = 0;
    for (;;) {
        std::vector<Choice> choices;
        int const count = int(sizeof(sizes) / sizeof(sizes[0]));
        for (int i = page; i < std::min(page + 6, count); ++i)
            choices.push_back({100 + i, std::to_string(sizes[i][0]) + " x " + std::to_string(sizes[i][1]), 110, 90 + (i - page) * 44, 420});
        choices.insert(choices.end(), {{1, "Previous", 110, 390, 125, page > 0}, {2, "Next", 255, 390, 125, page + 6 < count}, {3, "Back", 400, 390, 130}});
        int const result = menu.Show("Phone / Tablet Resolutions", choices);
        if (result == 1) page = std::max(0, page - 6);
        else if (result == 2) page = std::min(page + 6, (count - 1) / 6 * 6);
        else if (result >= 100 && result < 100 + count) {
            if (!Android_Video_Save_Custom_Resolution(sizes[result-100][0], sizes[result-100][1])) menu.Message("Display", "Could not save the resolution.");
            else return;
        } else return;
    }
}

void Display_Settings(Menu & menu)
{
    for (;;) {
        int active_w, active_h, saved_w, saved_h;
        Android_Video_Get_Game_Size(active_w, active_h); Android_Video_Pending_Resolution(saved_w, saved_h);
        int const result = menu.Show("Display Resolution", {
            {1, "Auto", 110, 166, 205}, {2, "Native display", 325, 166, 205},
            {3, "Phone / Tablet Sizes", 110, 210, 420}, {4, "Custom Width / Height", 110, 254, 420},
            {5, "Back", 220, 390, 200}},
            {Parameter_Label("Active", std::to_string(active_w) + " x " + std::to_string(active_h)),
             Parameter_Label("Saved", std::to_string(saved_w) + " x " + std::to_string(saved_h)),
             active_w == saved_w && active_h == saved_h ? "Saved resolution is active." : "Force stop and reopen to apply the saved size.",
             "Menus stay readable; black bars keep the aspect ratio."});
        if (result == 1) { if (!Android_Video_Save_Resolution(0)) menu.Message("Display", "Could not save the setting."); }
        else if (result == 2) {
            int w = 0, h = 0;
            if (!Android_Video_Window_Size(w,h) || !Android_Video_Save_Custom_Resolution(w,h))
                menu.Message("Display", "Native size is unsupported or the setting could not be saved.");
        } else if (result == 3) Common_Resolutions(menu);
        else if (result == 4) Custom_Resolution(menu);
        else return;
    }
}

void Controller_Controls(Menu & menu)
{
	using namespace android_controller;
	static constexpr char const * buttons[] = {"D-pad Up", "D-pad Right", "D-pad Down", "D-pad Left",
		"A / Cross", "B / Circle", "X / Square", "Y / Triangle", "Right Bumper", "Start"};
	static constexpr char const * actions[] = {"Unassigned", "Recall Group 1", "Recall Group 2",
		"Recall Group 3", "Recall Group 4", "Assign Group 1", "Assign Group 2", "Assign Group 3",
		"Assign Group 4", "Centre on Base", "Stop", "Guard", "Deselect", "Options", "All Units", "Scatter"};
	for (;;) {
		int const speed = AndroidControls.ControllerSpeed.load();
		int const deadZone = AndroidControls.ControllerDeadZone.load();
		int const result = menu.Show("Controller + Touch", {
			{1, "-", 110, 120, 42, speed > 1},
			{30, "Stick Pan Speed: " + std::to_string(speed), 160, 120, 320, false},
			{2, "+", 488, 120, 42, speed < 16},
			{3, "-", 110, 165, 42, deadZone > 5},
			{31, "Stick Dead Zone: " + std::to_string(deadZone) + "%", 160, 165, 320, false},
			{4, "+", 488, 165, 42, deadZone < 50},
			{5, "Button Shortcuts", 110, 215, 420},
			{6, "Left Bumper + Button Shortcuts", 110, 260, 420},
			{7, "Reset Controller", 110, 390, 205}, {8, "Back", 325, 390, 205}},
			{"Use the left stick to pan while playing by touch."});
		if (result == 0 || result == 8) return;
		if (result == 1 || result == 2) AndroidControls.ControllerSpeed = speed + (result == 1 ? -1 : 1);
		if (result == 3 || result == 4) AndroidControls.ControllerDeadZone = deadZone + (result == 3 ? -5 : 5);
		if (result == 7) {
			if (!menu.Confirm("Reset controller?", "Restore the default controller settings?")) continue;
			AndroidControls.ControllerSpeed = 8;
			AndroidControls.ControllerDeadZone = 20;
			for (int i = 0; i < BindingCount; ++i) AndroidControls.ControllerBindings[i] = Defaults[i];
		}
		if (result == 5 || result == 6) {
			int const offset = result == 6 ? ButtonCount : 0;
			for (;;) {
				std::vector<Choice> choices;
				for (int i = 0; i < ButtonCount; ++i) {
					int const binding = AndroidControls.ControllerBindings[offset + i].load();
					choices.push_back({100 + i, std::string(buttons[i]) + ": " + actions[binding],
						80 + (i % 2) * 245, 120 + (i / 2) * 43, 235});
				}
				choices.push_back({1, "Back", 220, 390, 200});
				int const picked = menu.Show(result == 6 ? "Left Bumper Shortcuts" : "Controller Shortcuts", choices);
				if (picked < 100 || picked >= 100 + ButtonCount) break;
				choices.clear();
				for (int i = 0; i < ActionCount; ++i) {
					choices.push_back({100 + i, actions[i], 110 + (i % 2) * 215, 81 + (i / 2) * 38, 205});
				}
				choices.push_back({1, "Back", 220, 390, 200});
				int const action = menu.Show(buttons[picked - 100], choices);
				if (action >= 100 && action < 100 + ActionCount)
					AndroidControls.ControllerBindings[offset + picked - 100] = action - 100;
			}
		}
		if (!Android_Save_Control_Settings()) menu.Message("Controller", "Settings active, but could not save to storage.");
	}
}

#include "battlefield_menu.inc"
void Touch_Controls(Menu & menu)
{
	static char const * const placementNames[] = {"Hidden", "Bottom", "Top", "Split"};
	for (;;) {
		int const speed = AndroidControls.PanSpeed.load();
		int const delay = AndroidControls.DoubleTapMilliseconds.load();
		int const result = menu.Show("Touch Controls", {
			{1, AndroidControls.ControlScheme.load() == ANDROID_CONTROL_MODERN ? "Scheme: Modern Touch" : "Scheme: Original Touch", 110, 86, 420},
			{11, Toggle("Swap pan / box drag", AndroidControls.SwapDragGestures.load()), 110, 130, 420},
			{4, Toggle("Edge scrolling", AndroidControls.EdgeScrolling.load()), 110, 174, 420},
			{5, "-", 110, 218, 42, speed > 1},
			{30, Parameter_Label("Camera speed", std::to_string(speed)), 160, 218, 320, false},
			{6, "+", 488, 218, 42, speed < 16},
			{7, "-", 110, 262, 42, delay > 150},
			{31, Parameter_Label("Double-tap", std::to_string(delay) + " " + Menu_Label("ms")), 160, 262, 320, false},
			{8, "+", 488, 262, 42, delay < 500},
			{12, std::string("Tactical shortcuts: ") + placementNames[AndroidControls.ShortcutPlacement.load()], 110, 306, 420},
			{13, Toggle("Confirm Placement", AndroidControls.ConfirmPlacement.load()), 110, 346, 205},
			{14, "Customize Shortcuts", 325, 346, 205},
			{15, "Controller + Touch", 110, 386, 205},{16,"Battlefield 2.0",325,386,205},
			{9, "Reset Controls", 110, 426, 205}, {10, "Back", 325, 426, 205}});
		if (result == 1) {
int const scheme = menu.Show("Control Schemes", {
{2, AndroidControls.ControlScheme.load() == ANDROID_CONTROL_MODERN ? "Modern Touch (active)" : "Modern Touch", 110, 150, 420},
{1, "Original Touch (disabled)", 110, 194, 420, false},
{3, "Classic Cursor - coming later", 110, 238, 420, false},
{4, "Advanced Touch - coming later", 110, 282, 420, false},
{5, "Controls Guide", 110, 336, 205},
{6, "Back", 325, 336, 205}},
{"Modern Touch is the only enabled scheme."});

if (scheme == 2) {
AndroidControls.ControlScheme = ANDROID_CONTROL_MODERN;
} else if (scheme == 5) {
Touch_Controls_Guide(menu);
continue;
} else {
continue;
}

if (!Android_Save_Control_Settings())
menu.Message("Touch Controls", "Settings active, but could not save to storage.");
continue;
}
if (result == 4) AndroidControls.EdgeScrolling = !AndroidControls.EdgeScrolling.load();
		else if (result == 12) {
            auto & buttons = touch_shortcuts::settings;
            buttons.placement = (AndroidControls.ShortcutPlacement.load() + 1) % 4;
            AndroidControls.ShortcutPlacement = buttons.placement;
            if (!buttons.save(User_File_Write_Name("TACTICAL-CONTROLS.cfg")))
                menu.Message("Tactical Buttons", "Could not save panel placement.");
        }
		else if (result == 16) { Battlefield_Menu(menu); continue; }
        else if (result == 15) { Controller_Controls(menu); continue; }
		else if (result == 13) AndroidControls.ConfirmPlacement = !AndroidControls.ConfirmPlacement.load();
		else if (result == 14) {
			int const action = menu.Show("Customize Shortcuts", {
				{1, "Move Panels", 110, 210, 420, ScenarioActive && AndroidControls.ShortcutPlacement.load() != 0},
				{2, "Reset Panel Positions", 110, 255, 420}, {3, "Back", 220, 355, 200}},
				{"During a match, return to the battlefield.", "Drag each panel, then tap Done."});
			if (action == 1) { AndroidEditShortcuts = true; return; }
			if (action != 2) continue;
			AndroidControls.GroupsPosition.X = AndroidControls.GroupsPosition.Y = -1;
			AndroidControls.OrdersPosition.X = AndroidControls.OrdersPosition.Y = -1;
		}
		else if (result == 11) AndroidControls.SwapDragGestures = !AndroidControls.SwapDragGestures.load();
		else if (result == 5 || result == 6) AndroidControls.PanSpeed = std::clamp(speed + (result == 6 ? 1 : -1), 1, 16);
		else if (result == 7 || result == 8) AndroidControls.DoubleTapMilliseconds = std::clamp(delay + (result == 8 ? 50 : -50), 150, 500);
		else if (result == 9) {
			if (!menu.Confirm("Reset touch controls?", "Restore the default Modern Touch controls?")) continue;
			Android_Reset_Control_Settings();
            touch_shortcuts::settings = {};
            touch_shortcuts::settings.loaded = true;
            if (!touch_shortcuts::settings.save(User_File_Write_Name("TACTICAL-CONTROLS.cfg")))
                menu.Message("Tactical Buttons", "Could not save the default button settings.");
		} else return;
		if (!Android_Save_Control_Settings()) menu.Message("Touch Controls", "Settings active, but could not save to storage.");
	}
}

void Support(Menu & menu)
{
	for (;;) {
		int const result = menu.Show("Support OpenTS-A", {
			{1, "Ko-fi", 170, 285, 300},
			{2, "GitHub Sponsors", 170, 335, 300},
			{3, "Back", 170, 390, 300}}, {
			"Support development by GEARS0FUMP45.",
			"Donations are optional. All features stay free.",
			"Support does not purchase game files or content.",
			"Links open in your browser.",
			"Unofficial; not affiliated with Electronic Arts."});
		if (result != 1 && result != 2) return;
		if (!Android_Open_Url(result == 1 ? AndroidSupport::KoFi : AndroidSupport::Sponsors))
			menu.Message("Support OpenTS-A", "Could not open a browser. Please try again later.");
	}
}

void About(Menu & menu)
{
	for (;;) {
		int const result = menu.Show("About OpenTS-A", {
			{1, "Support Development", 170, 290, 300},
			{2, "OpenTS Project", 170, 335, 300},
			{3, "Back", 170, 390, 300}}, {
			"Android port by GEARS0FUMP45.",
			"Based on OpenTS by the OpenTS developers.",
			"Tiberian Sun was created by Westwood Studios",
			"and published by Electronic Arts.",
			"Unofficial; not affiliated with Electronic Arts."});
		if (result == 1) Support(menu);
		else if (result == 2) {
			if (!Android_Open_Url(AndroidSupport::Upstream))
				menu.Message("About OpenTS-A", "Could not open a browser. Please try again later.");
		} else return;
	}
}

void Controls(Menu & menu)
{
	for (;;) {
		std::vector<Choice> choices;
		int const values[] = {6 - Options.GameSpeed, 6 - Options.ScrollRate, Options.DetailLevel};
		char const * names[] = {"Game Speed", "Scroll Rate", "Visual Details"};
		for (int i = 0; i < 3; ++i) {
			choices.push_back({10 + i * 2, "-", 115, 86 + i * 40, 42, values[i] > 0});
			choices.push_back({30 + i, std::string(names[i]) + ": " + std::to_string(values[i] + 1), 170, 86 + i * 40, 300, false});
			choices.push_back({11 + i * 2, "+", 483, 86 + i * 40, 42, values[i] < (i == 2 ? 2 : 6)});
		}
		choices.insert(choices.end(), {{1, Toggle("Sidebar Text", Options.SidebarCameoText), 110, 210, 205},
			{2, Toggle("Target Lines", Options.ActionLines), 325, 210, 205}, {3, Toggle("Tooltips", Options.ToolTips), 110, 250, 205},
			{4, Toggle("Scroll Coasting", Options.ScrollMethod == 0), 325, 250, 205}, {5, "Touch Controls", 110, 290, 205}, {41, "Display", 325, 290, 205},
			{9, "About OpenTS-A", 110, 370, 205},
			{40, "Check for updates", 325, 370, 205, !ScenarioActive},
			{6, "Sound", 110, 410, 125, AudioEngine.Is_Available()}, {7, "Keyboard", 255, 410, 125}, {8, "Options Menu", 400, 410, 130}});
		choices.push_back({42, "Tactical Buttons / Help", 110, 330, 205});
		choices.push_back({43, "Game Files", 325, 330, 205, !ScenarioActive});
		int const result = menu.Show("Game Controls", choices);
		if (result == 42) Tactical_Settings(menu);
		else if (result == 1) { Options.SidebarCameoText = !Options.SidebarCameoText; Map.Toggle_Cameo_Text(Options.SidebarCameoText); }
		else if (result == 2) { Options.ActionLines = !Options.ActionLines; TechnoClass::Set_Action_Lines(Options.ActionLines); }
		else if (result == 3) { Options.ToolTips = !Options.ToolTips; if (ToolTips) ToolTips->Activate(Options.ToolTips); }
		else if (result == 4) Options.ScrollMethod = Options.ScrollMethod == 0 ? 1 : 0;
		else if (result == 5) Touch_Controls(menu);
		else if (result == 6) Sound(menu);
		else if (result == 7) Keyboard_Menu(menu);
		else if (result == 9) About(menu);
		else if (result == 41) Display_Settings(menu);
		else if (result == 40) { if (!Android_Open_Updates()) menu.Message("Updates", "Could not open update settings."); }
		else if (result == 43) { if (!Android_Open_Game_Importer()) menu.Message("Game Files", "Could not open the Android importer."); }
		else if (result >= 10 && result <= 15) {
			int const delta = (result & 1) ? 1 : -1;
			if (result < 12) {
				int const speed = std::clamp(Options.GameSpeed - delta, 0, 6);
				if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) Options.GameSpeed = speed;
				else OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::GAMESPEED, speed));
			} else if (result < 14) Options.ScrollRate = std::clamp(Options.ScrollRate - delta, 0, 6);
			else { Options.DetailLevel = std::clamp(Options.DetailLevel + delta, 0, 2); if (ScenarioActive) Map.Reinit_Cell_Drawers(); }
		} else { Options.Save_Settings(); return; }
	}
}

}

namespace {

int Choose_Menu_Item(Menu & menu, char const * title, std::vector<std::string> const & names)
{
	int page = 0;
	for (;;) {
		std::vector<Choice> choices;
		for (int i = page; i < std::min(page + 6, int(names.size())); ++i) {
			choices.push_back({100 + i - page, names[i], 110, 85 + (i - page) * 45, 420});
		}
		choices.insert(choices.end(), {{1, "Previous", 110, 390, 125, page > 0},
			{2, "Next", 255, 390, 125, page + 6 < int(names.size())}, {3, "Back", 400, 390, 130}});
		int const result = menu.Show(title, choices);
		if (result >= 100) return page + result - 100;
		if (result == 1) page -= 6;
		else if (result == 2) page += 6;
		else return -1;
	}
}

bool Main_Campaign(Menu & menu)
{
	std::vector<int> ids;
	std::vector<std::string> names;
	for (int i = 0; i < Campaigns.Count(); ++i) {
		CampaignClass const * campaign = Campaigns[i];
		if (campaign == nullptr) continue;
		bool const available = Addon_Enabled(ADDON_ANY)
			? campaign->RequiredAddon != ADDON_BASE_GAME && Addon_Enabled(AddonType(campaign->RequiredAddon))
			: campaign->RequiredAddon == ADDON_BASE_GAME;
		if (available && CCFileClass(campaign->ScenarioName).Is_Available()) {
			ids.push_back(i);
			auto const * scenario = campaign->ScenarioName;
            if (Has_Menu_Translations() && (!stricmp(scenario, "GDI1A.MAP") || !stricmp(scenario, "FSGDI01.MAP")))
                names.push_back(Android_Spanish_Game() ? "Campaña de la GDI" : Android_French_Game() ? "Campagne du GDI" : "GDI-Kampagne");
            else if (Has_Menu_Translations() && (!stricmp(scenario, "NOD1A.MAP") || !stricmp(scenario, "FSNOD01.MAP")))
                names.push_back(Android_Spanish_Game() ? "Hermandad de Nod" : Android_French_Game() ? "Confrérie du Nod" : "Bruderschaft von Nod");
            else names.push_back(campaign->Description);
		}
	}
	if (names.empty()) { menu.Message("New Campaign", "No installed campaigns were found."); return false; }
	for (;;) {
		int const selected = Choose_Menu_Item(menu, "New Campaign", names);
		if (selected < 0) return false;
		int const difficulty = menu.Show("Difficulty", {{1, "Easy", 195, 130, 250},
			{2, "Normal", 195, 180, 250}, {3, "Hard", 195, 230, 250}, {4, "Back", 195, 390, 250}});
		if (difficulty < 1 || difficulty > 3) continue;
		new (&Environment) EnvironmentClass;
		Options.Difficulty = difficulty - 1;
		Scen->Campaign = CampaignType(ids[selected]);
		Session.Type = GAME_NORMAL;
		Session.LoadGame = false;
		return true;
	}
}

// The desktop dialog saves a .SED file and hands it to the normal scenario loader.
int Save_Skirmish_Seed()
{
	auto & seed = RandomMapGen.SeedData;
	seed.NumPlayers = Session.Options.AIPlayers + 1;
	seed.Fixup_Settings();
	if (!seed.Save(RANDOM_MAP_FILE_NAME)) return -1;
	for (int i = 0; i < Session.Scenarios.Count(); ++i) {
		if (!stricmp(Session.Scenarios[i]->Get_Filename(), RANDOM_MAP_FILE_NAME)) return i;
	}
	Session.Scenarios.Add(new MultiMission(RANDOM_MAP_FILE_NAME, seed.MapDescription));
	return Session.Scenarios.Count() - 1;
}

bool Configure_Skirmish_Seed(Menu & menu)
{
	auto & seed = RandomMapGen.SeedData;
	char const * const biomes[] = {"Tundra", "Taiga", "Temperate", "Desert", "Mutated"};
	char const * const times[] = {"Morning", "Afternoon", "Dusk", "Night"};
	char const * const sizes[] = {"Small", "Medium", "Large", "Very Large"};
	struct TerrainSetting { char const * Label; int MapSeedClass::* Value; };
	static constexpr TerrainSetting terrain[] = {
		{"Hills", &MapSeedClass::Hills}, {"Water", &MapSeedClass::WaterAmount},
		{"Cliffs", &MapSeedClass::Cliffs}, {"Accessibility", &MapSeedClass::Accessibility},
		{"Tiberium Amount", &MapSeedClass::Tiberium}, {"Tiberium Fields", &MapSeedClass::TiberiumLayout},
		{"Vegetation", &MapSeedClass::Vegetation}, {"Cities", &MapSeedClass::Cities},
	};
	bool const firestorm = Addon_Enabled(ADDON_FIRESTORM);
	if (!firestorm && seed.Biome == BIOME_MUTATED) seed.Biome = BIOME_TEMPERATE;
	int page = 0;
	for (;;) {
		int const biomeCount = firestorm ? BIOME_COUNT : BIOME_MUTATED;
		std::vector<Choice> choices;
		if (page == 0) {
			choices = {{10, std::string("Biome: ") + biomes[seed.Biome], 110, 115, 205},
				{11, std::string("Time: ") + times[seed.Time], 325, 115, 205},
				{12, std::string("Width: ") + sizes[seed.Width], 110, 155, 205},
				{13, std::string("Height: ") + sizes[seed.Height], 325, 155, 205},
				{14, "Seed: " + std::to_string(seed.Seed), 110, 195, 205},
				{15, "Randomize Settings", 325, 195, 205},
				{16, Toggle("Tiberium Wildlife", seed.TiberiumWildlife != 0), 110, 235, 205},
				{17, "Veinholes: " + std::to_string(seed.VeinholeMonsters), 325, 235, 205},
				{18, Toggle("Ion Storms", seed.UseIonStorms), 110, 275, 205, firestorm},
				{19, Toggle("Blue Tiberium", seed.UseBlueTiberium), 325, 275, 205, firestorm},
				{20, Toggle("Time Changes", seed.UseTransitions), 110, 315, 205, firestorm},
				{2, "Terrain Settings", 325, 315, 205}};
		} else {
			for (int i = 0; i < int(std::size(terrain)); ++i) {
				auto const & setting = terrain[i];
				choices.push_back({30 + i, std::string(setting.Label) + ": " + std::to_string(seed.*setting.Value),
					110 + (i % 2) * 215, 115 + (i / 2) * 42, 205});
			}
			choices.push_back({2, "Map Settings", 220, 315, 200});
		}
		choices.insert(choices.end(), {{1, "Use Random Map", 110, 390, 205}, {3, "Cancel", 325, 390, 205}});
		int const result = menu.Show("Random Map", choices);
		if (result == 1) return true;
		if (result == 0 || result == 3) return false;
		if (result == 2) page = 1 - page;
		else if (result == 10) seed.Biome = (seed.Biome + 1) % biomeCount;
		else if (result == 11) seed.Time = (seed.Time + 1) % TIME_OF_DAY_COUNT;
		else if (result == 12) seed.Width = (seed.Width + 1) % MAPSIZE_COUNT;
		else if (result == 13) seed.Height = (seed.Height + 1) % MAPSIZE_COUNT;
		else if (result == 14) seed.Seed = int(std::random_device{}() & 65535);
		else if (result == 15) seed.Randomize();
		else if (result == 16) seed.TiberiumWildlife = seed.TiberiumWildlife ? 0 : 30;
		else if (result == 17) seed.VeinholeMonsters = (seed.VeinholeMonsters + 1) % 6;
		else if (result == 18) seed.UseIonStorms = !seed.UseIonStorms;
		else if (result == 19) seed.UseBlueTiberium = !seed.UseBlueTiberium;
		else if (result == 20) seed.UseTransitions = !seed.UseTransitions;
		else if (result >= 30 && result < 30 + int(std::size(terrain))) {
			int & value = seed.*terrain[result - 30].Value;
			value = value >= 100 ? 0 : std::min(100, (value / 10 + 1) * 10);
		}
	}
}

bool Main_Skirmish(Menu & menu)
{
	Session.Type = GAME_SKIRMISH;
	Session.Read_MultiPlayer_Settings();
	Prepare_Side_Roster();
	Session.Read_Scenario_Descriptions();
	std::vector<int> maps, houses, capacities;
	std::vector<std::string> names;
	for (int i = 0; i < Session.Scenarios.Count(); ++i) {
		auto const * file = Session.Scenarios[i]->Get_Filename();
		if (!stricmp(file, RANDOM_MAP_FILE_NAME) || !CCFileClass(file).Is_Available()) continue;
		int const capacity = RandomMapWaypointCount(i);
		if (capacity >= 2) {
			capacities.push_back(std::min(capacity, MAX_PLAYERS));
			maps.push_back(i);
			names.push_back(Session.Scenarios[i]->Description());
		}
	}
	for (int i = 0; i < HouseTypes.Count(); ++i) {
		if (HouseTypes[i]->IsMultiplay) houses.push_back(i);
	}
	if (houses.empty()) { menu.Message("Skirmish", "No playable skirmish sides were found."); return false; }
	int selected = maps.empty() ? -1 : 0;
	auto const savedSide = std::find(houses.begin(), houses.end(), int(Session.House));
	int side = savedSide == houses.end() ? 0 : int(savedSide - houses.begin());
	int colour = std::clamp(Session.PrefColor, 0, MAX_PLAYERS - 1);
	std::string name = Session.Handle;
	Lobby_Map_Preview preview;
	bool random = maps.empty();
	auto & seed = RandomMapGen.SeedData;
	if (seed.Seed == -1) {
		seed.NumPlayers = std::clamp(Session.Options.AIPlayers + 1, 2, MAX_PLAYERS);
		seed.Randomize();
	}
	int const maxCredits = std::max(2500, Rule->MPMaxMoney);
	Session.Options.AIPlayers = std::clamp(Session.Options.AIPlayers, 1, 7);
	Session.Options.AIDifficulty = DiffType(std::clamp(int(Session.Options.AIDifficulty), 0, 2));
	Session.Options.Credits = std::clamp(Session.Options.Credits, 2500, maxCredits);
	BuildLevel = std::clamp(BuildLevel, 1, MPLAYER_BUILD_LEVEL_MAX);
	Session.Options.UnitCount = std::clamp(Session.Options.UnitCount, SessionClass::CountMin[1], SessionClass::CountMax[1]);
	if (Session.Options.ShortGame) Session.Options.Bases = true;
	for (;;) {
		int const capacity = random ? MAX_PLAYERS : capacities[selected];
		Session.Options.AIPlayers = std::min(Session.Options.AIPlayers, capacity - 1);
		char const * difficulty[] = {"Easy", "Normal", "Hard"};
		int const result = menu.Show("Skirmish", {
			{1, "Map: " + (random ? std::string("Random Map") : names[selected]), 110, 80, 420},
			{2, std::string("Side: ") + HouseTypes[houses[side]]->GivenName.c_str(), 110, 116, 205},
			{3, "AI Players: " + std::to_string(Session.Options.AIPlayers), 325, 116, 205},
			{4, std::string("AI: ") + difficulty[Session.Options.AIDifficulty], 110, 152, 205},
			{5, "Credits: " + std::to_string(Session.Options.Credits), 325, 152, 205},
			{6, "Tech Level: " + std::to_string(BuildLevel), 110, 188, 205},
			{7, Toggle("Crates", Session.Options.Goodies), 325, 188, 205},
			{8, Toggle("Short Game", Session.Options.ShortGame), 110, 224, 205},
			{9, Toggle("Fog of War", Session.Options.FogOfWar), 325, 224, 205},
			{10, "Starting Units: " + std::to_string(Session.Options.UnitCount), 110, 260, 205},
			{11, "Game Speed: " + std::to_string(7 - std::clamp(Session.Options.GameSpeed, 0, 6)), 325, 260, 205},
			{12, "Name: " + (name.empty() ? std::string("Player") : name), 110, 296, 205},
			{13, std::string("Colour: ") + Lobby_Colours[colour], 325, 296, 205},
			{14, "Game Rules", 110, 332, 205},
			{15, random ? "Random Map Settings" : "Map Preview", 325, 332, 205},
			{20, "Start Game", 130, 390, 175}, {21, "Cancel", 335, 390, 175}});
		if (result == 1) {
			auto choices = names;
			choices.insert(choices.begin(), "Random Map");
			int const map = Choose_Menu_Item(menu, "Select Map", choices);
			if (map == 0 && Configure_Skirmish_Seed(menu)) random = true;
			if (map > 0) { selected = map - 1; random = false; }
		}
		else if (result == 2) side = (side + 1) % houses.size();
		else if (result == 3) Session.Options.AIPlayers = Session.Options.AIPlayers % (capacity - 1) + 1;
		else if (result == 4) Session.Options.AIDifficulty = DiffType((Session.Options.AIDifficulty + 1) % 3);
		else if (result == 5) Session.Options.Credits = Session.Options.Credits >= maxCredits ? 2500 : std::min(maxCredits, Session.Options.Credits + 500);
		else if (result == 6) BuildLevel = BuildLevel % MPLAYER_BUILD_LEVEL_MAX + 1;
		else if (result == 7) Session.Options.Goodies = !Session.Options.Goodies;
		else if (result == 8) {
			Session.Options.ShortGame = !Session.Options.ShortGame;
			if (Session.Options.ShortGame) Session.Options.Bases = true;
		}
		else if (result == 9) Session.Options.FogOfWar = !Session.Options.FogOfWar;
		else if (result == 10) Session.Options.UnitCount = Session.Options.UnitCount >= SessionClass::CountMax[1] ? SessionClass::CountMin[1] : Session.Options.UnitCount + 1;
		else if (result == 11) Session.Options.GameSpeed = (std::clamp(Session.Options.GameSpeed, 0, 6) + 6) % 7;
		else if (result == 12) {
			auto const entered = Compose_Chat(menu, Menu_Label("Skirmish Player Name"), {}, false, true);
			if (!entered.empty()) name = entered.substr(0, sizeof(Session.Handle) - 1);
		}
		else if (result == 13) {
			std::vector<std::string> colours(Lobby_Colours.begin(), Lobby_Colours.begin() + MAX_PLAYERS);
			if (Has_Menu_Translations()) {
                for (auto & label : colours) label = Localized_Menu_Value(label);
            }
            int const picked = Choose_Menu_Item(menu, "Player Colour", colours);
			if (picked >= 0) colour = picked;
		}
		else if (result == 14) {
			for (;;) {
				int const rule = menu.Show("Skirmish Game Rules", {
					{1, Toggle("Starting Bases", Session.Options.Bases), 110, 130, 205},
					{2, Toggle("Destroyable Bridges", Session.Options.BridgeDestruction), 325, 130, 205},
					{3, Toggle("MCV Redeploy", Session.Options.MCVRedeploy), 110, 175, 205},
					{4, Toggle("Multi Engineer", Session.Options.CrapEngineers), 325, 175, 205},
					{5, "Back", 220, 390, 200}});
				if (rule == 1) {
					Session.Options.Bases = !Session.Options.Bases;
					if (!Session.Options.Bases) Session.Options.ShortGame = false;
				} else if (rule == 2) Session.Options.BridgeDestruction = !Session.Options.BridgeDestruction;
				else if (rule == 3) Session.Options.MCVRedeploy = !Session.Options.MCVRedeploy;
				else if (rule == 4) Session.Options.CrapEngineers = !Session.Options.CrapEngineers;
				else break;
			}
		}
		else if (result == 15) {
			if (random) Configure_Skirmish_Seed(menu);
			else {
				preview.Load(Session.Scenarios[maps[selected]]->Get_Filename());
				menu.Show("Map Preview", {{1, "Back", 220, 390, 200}}, {names[selected]}, false, {}, false,
					[&](int ox) { preview.Draw(Rect(130 + ox, 100, 380, 265)); });
			}
		}
		else if (result == 20) {
			int const map = random ? Save_Skirmish_Seed() : maps[selected];
			if (map < 0) { menu.Message("Skirmish", "Could not save the random map settings."); continue; }
			if (RandomMapWaypointCount(map) < Session.Options.AIPlayers + 1) {
				menu.Message("Skirmish", "Choose fewer AI players or a larger map.");
				continue;
			}
			if (!Set_Scenario_Info_From_Index(map)) { menu.Message("Skirmish", "The selected map could not be opened."); continue; }
			Session.Options.ScenarioIndex = map;
			Session.House = HousesType(houses[side]);
			Session.ColorIdx = colour;
			snprintf(Session.Handle, sizeof(Session.Handle), "%s", name.empty() ? "Player" : name.c_str());
			Session.Options.HarvTruce = false;
			for (int i = 0; i < Session.Computers.Count(); ++i) delete Session.Computers[i];
			Session.Computers.Clear();
			Session.PrefColor = Session.ColorIdx;
			for (int i = 0; i < Session.Players.Count(); ++i) delete Session.Players[i];
			Session.Players.Clear();
			NodeNameType * player = new NodeNameType{};
			snprintf(player->Name, sizeof(player->Name), "%s", Session.Handle[0] ? Session.Handle : "Player");
			player->Player.House = Session.House;
			player->Player.Color = Session.ColorIdx;
			player->Player.ProcessTime = -1;
			Session.Players.Add(player);
			Session.Options.AIPlayers = std::min(Session.Options.AIPlayers, 7);
			Session.Suspended = false;
			Session.LoadGame = false;
			Options.GameSpeed = Session.Options.GameSpeed;
			Session.Write_MultiPlayer_Settings();
			return true;
		} else return false;
	}
}

}

namespace { bool ImportButtonVisible = false; }

void Android_Show_Import_Button(bool visible) { ImportButtonVisible = visible; }

bool Android_Import_Button_Hit(int x, int y)
{
	x -= (VisibleSurface->Get_Width() - 640) / 2;
	return x >= 190 && x < 450 && y >= 46 && y < 76;
}

void Android_Draw_Import_Button(Surface * surface)
{
	if (!ImportButtonVisible) return;
	Surface * previous = LogicalSurface;
	LogicalSurface = surface;
	auto const caption = Menu_Label("Import Game Files");
	MenuButton button(200, caption.c_str(), TPF_BUTTON, 190 + (surface->Get_Width() - 640) / 2, 46, 260, 30);
	button.Draw_Me(true);
	LogicalSurface = previous;
}

bool Android_Has_Saved_Games(void)
{
	auto const saves = Saves();
	return std::any_of(saves.begin(), saves.end(), [](SaveEntry const & entry) { return entry.Valid; });
}

bool Android_Co_Commander_Debrief(bool won)
{
	std::array<std::string, AndroidLanProbe::MAX_SEATS> commanders;
	for (int index = 0; index < Session.Players.Count(); ++index) {
		auto const * node = Session.Players[index];
		if (node && node->Name[0] >= '1' && node->Name[0] < '1' + int(commanders.size())) {
			commanders[node->Name[0] - '1'] = node->Name;
		}
	}
	long alliedUnits = 0, alliedStructures = 0, enemyUnits = 0, enemyStructures = 0;
	for (int index = 0; index < Houses.Count(); ++index) {
		auto const * house = Houses[index];
		if (house == PlayerPtr || (PlayerPtr->Is_Ally(house) && house->Is_Ally(PlayerPtr))) {
			alliedUnits += house->UnitsLost;
			alliedStructures += house->BuildingsLost;
		} else {
			enemyUnits += house->UnitsLost;
			enemyStructures += house->BuildingsLost;
		}
	}
	unsigned const elapsed = Scen->ElapsedTimer / TIMER_SECOND;
	char missionTime[48];
	snprintf(missionTime, sizeof(missionTime), "%s%u:%02u", Lobby_Text("Mission time  ").c_str(), elapsed / 60, elapsed % 60);
	Draw_Menu_Background();
	Show_Mouse();
	Menu menu;
	std::vector<std::string> lines{"Co-Commanders"};
	lines.push_back("Unit orders / Production orders / Units passed");
    for(size_t i=0;i<commanders.size();++i)if(!commanders[i].empty())
        lines.push_back(commanders[i].substr(0,20)+"   "+Android_Commander_Stats(int(i)));
	lines.insert(lines.end(), {"", missionTime,
		Lobby_Text("Credits remaining  ") + std::to_string(PlayerPtr->Available_Money()), "",
		Lobby_Text("Allied losses  ") + std::to_string(alliedUnits) + Lobby_Text(" units, ") + std::to_string(alliedStructures) + Lobby_Text(" structures"),
		Lobby_Text("Enemy losses  ") + std::to_string(enemyUnits) + Lobby_Text(" units, ") + std::to_string(enemyStructures) + Lobby_Text(" structures")});
	return menu.Show(won ? "Mission accomplished" : "Mission failed",
		{{1, "Continue", 220, 390, 200}}, lines) == 1;
}

std::string Android_Co_Commander_Choose_Next(std::vector<std::string> const & missions,
	std::function<bool()> poll)
{
	Menu menu;
	return Select_Campaign_Mission(menu, "Choose the next mission", missions, {}, std::move(poll));
}

bool Android_Co_Commander_Wait(std::function<bool()> poll)
{
	Menu menu;
	return menu.Show("Next campaign mission", {{1, "Return to menu", 220, 390, 200}},
		{"Waiting for all commanders to continue."}, false, std::move(poll)) == -1;
}

int Android_Shell_Menu(char const * section, DynamicVectorClass<int> const & disabled)
{
	bool const game_select = strcmp(section, "MainMenu") == 0;
	Draw_Menu_Background();
	Menu menu;
	std::vector<Choice> choices;
	if (game_select) {
		choices = {{GMENU_TIBSUN, "Tiberian Sun", 150, 130, 340},
			{GMENU_FIRESTORM, "Firestorm", 150, 175, 340, Addon_Installed(ADDON_FIRESTORM)},
			{NSEL_EXIT, "Exit", 150, 360, 340}};
	} else {
		choices = {{NSEL_START_NEW_GAME, "New Game", 150, 100, 340},
			{NSEL_LOAD_MISSION, "Load Game", 150, 140, 340},
			{NSEL_SKIRMISH, "Skirmish", 150, 180, 340},
			{NSEL_LAN, "Local Wi-Fi", 150, 220, 340},
			{NSEL_INTERNET, "Internet", 150, 260, 340},
			{NSEL_OPTIONS, "Options", 150, 300, 340},
			{NSEL_INTRO, "Intro / Sneak Peek", 150, 340, 340},
			{GMENU_BACK, "Back", 150, 390, 340}};
	}
	for (auto & choice : choices) {
		for (int id : disabled) if (choice.ID == id) choice.Enabled = false;
	}
	int const result = menu.Show(game_select ? "Main Menu" : section[0] == 'F' ? "Firestorm" : "Tiberian Sun", choices);
	return result == 0 && !game_select ? GMENU_BACK : result;
}


int Android_Main_Menu(void)
{
    route_ui::reset();
	AndroidEditShortcuts = false;
	static bool controls_loaded = false;
	if (!controls_loaded) { Android_Load_Control_Settings();
        touch_shortcuts::settings.placement = AndroidControls.ShortcutPlacement.load();
        touch_shortcuts::settings.load(User_File_Write_Name("TACTICAL-CONTROLS.cfg"));
        AndroidControls.ShortcutPlacement = touch_shortcuts::settings.placement;
        controls_loaded = true; }
	Session.Type = GAME_NORMAL;
	Android_LAN_Reset();
	std::string const networkError = Android_LAN_Take_Error();
	if (!networkError.empty()) { Menu notice; notice.Message("LAN match", networkError.c_str()); }
	ScenarioActive = false;
	TacticalActive = false;
	Session.Type = GAME_NORMAL;
	Session.LoadGame = false;
	NewMenuClass * shell = Get_New_Menu();
	// The initial -1 selects the Tiberian Sun / Firestorm page.
	for (;;) {
		int const selection = shell->Process_Game_Select();
		Menu menu;
		if (selection == NSEL_ANDROID_IMPORT) {
			if (!Android_Open_Game_Importer()) menu.Message("Import Game Files", "Could not open the Android importer.");
		} else if (selection == NSEL_START_NEW_GAME) {
			if (Main_Campaign(menu)) { Theme.Stop(); return 1; }
		} else if (selection == NSEL_LOAD_MISSION) {
			if (Save_Menu(menu, 2)) { Theme.Stop(); return 2; }
		} else if (selection == NSEL_SKIRMISH) {
			if (Main_Skirmish(menu)) { Theme.Stop(); return 3; }
			Session.Type = GAME_NORMAL;
		} else if (selection == NSEL_LAN || selection == NSEL_INTERNET) {
			if (Local_Network(menu, selection == NSEL_INTERNET)) { Theme.Stop(); return 3; }
		} else if (selection == NSEL_OPTIONS) {
			Controls(menu);
		} else if (selection == NSEL_INTRO) {
			if (CCFileClass("SIZZLE1.VQA").Is_Available()) Play_Movie("SIZZLE1.VQA");
			else menu.Message("Intro / Sneak Peek", "The intro movie is not installed.");
		} else if (selection == NSEL_EXIT) {
			if (menu.Confirm("Exit game?", "Close OpenTS? Save your mission before leaving.")) return 0;
		} else if (selection == NSEL_OLD_MENU) {
			menu.Message("Main Menu", "Install GMENU.MIX and its NEWMENU.INI artwork.");
			return 0;
		}
	}
}



bool Android_Match_Chat_Button(int & x)
{
	if (!ScenarioActive || !GameActive || Session.Play || Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH
		|| !Scen || Scen->IsInputLocked || AndroidMenuActive.load() || Movie_Is_Playing() || SpecialDialog != SDLG_NONE)
		return false;
	x = (VisibleSurface->Get_Width() - 64) / 2;
	return true;
}

void Android_Match_Chat_Menu()
{
	Menu menu(true);
	Surface * const previous = LogicalSurface;
	auto const message = Compose_Chat(menu, "Message everyone in the match");
	if (!message.empty() && GameActive) Chat_Send(message.c_str(), ChatScopeType::Everyone);
	LogicalSurface = previous;
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}

int Android_Game_Options_Menu(void)
{
	bool const networkMatch = Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && !Session.Play;
	Menu menu(networkMatch);
	Surface * const previous = LogicalSurface;
	for (;;) {
		bool const solo = Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH;
		bool const present = solo && !Saves().empty();
		std::vector<Choice> choices = {{1, "Game Controls", 195, 86, 250},
			{2, "Restate Briefing", 195, 132, 250, Session.Type == GAME_NORMAL},
			{3, "Load Game", 195, 178, 250, present}, {4, "Save Game", 195, 224, 250, solo || SaveManager.Is_Multiplayer_Saving_Allowed()},
			{5, "Delete Game", 195, 270, 250, present}, {6, "Abort Mission", 195, 316, 250}, {8, "About OpenTS-A", 195, 354, 250}, {7, "Resume Mission", 195, 390, 250}};
		if (!solo) choices.erase(std::remove_if(choices.begin(), choices.end(), [](Choice const & c) { return c.ID == 2 || c.ID == 5; }), choices.end());
		if (networkMatch) choices.insert(choices.begin() + 1, {9, "Chat", 0, 0, 0});
        if(Android_LAN_Co_Commanders()){
            for(auto& choice:choices){
                if(choice.ID==3)choice={10,"Co-Commanders",0,0,0};
                if(choice.ID==4)choice={11,"Save battle",0,0,0,!Android_Shared_Skirmish() && Session.Players.Count()>=2};
                if(choice.ID==6 && Android_Commander_Guest())choice={12,"Leave team",0,0,0};
            }
        }
		for (size_t i = 0; i < choices.size(); ++i) {
			choices[i].X = 232; choices[i].Y = 130 + int(i) * 28; choices[i].Width = 176;
		}
		int const result = menu.Show("Options", choices, {}, true);
		if (result == 1) Controls(menu);
		else if (result == 2) Briefing(menu);
        else if(result==12 && Android_Commander_Guest()){
            if(menu.Confirm("Leave team?","Rejoining a running battle is unavailable.")){
                Queue_Exit();LogicalSurface=previous;return IDCANCEL;
            }
        }
        else if(result==11 && Android_LAN_Co_Commanders()){
            Android_Commander_Request(7);LogicalSurface=previous;return IDOK;
        }
        else if(result==10 && Android_LAN_Co_Commanders()){
            int local=Session.Local_Network_Player_ID();
            bool away=Android_Commander_Away(local);
            std::vector<Choice> tools={{10,"Ping next tap",110,146,204,!away},{11,"Extend line",326,146,204,!away},
                {12,away?"Return to command":"Step back and watch",110,185,420}};
            int y=226;
            for(int slot=0;slot<4;++slot){
                auto name=Android_Commander_Name(slot);
                if(name.empty())continue;
                bool self=false;
                for(int i=0;i<Session.Players.Count();++i)
                    if(Session.Players[i]->Player.ID==local && Session.Players[i]->Name[0]=='1'+slot)self=true;
                tools.push_back({20+slot,(self?"You - ":"Pass units to ")+name+"  "+Android_Commander_Stats(slot),110,y,420,!self && !away && CurrentObject.Count()>0});
                y+=38;
            }
            tools.push_back({1,"Back",220,390,200});
            int action=menu.Show("Co-Commanders",tools,{"Ping, then extend your route with another tap.","Unit orders / Production orders / Units passed","Stay connected while watching."});
            if(!GameActive || !Android_LAN_Co_Commanders())return IDOK;
            if(action>=10 && action<=23){
                Android_Commander_Request(action>=20?action-20:action-6);
                LogicalSurface=previous;return IDOK;
            }
        }
		else if (result == 8) About(menu);
		else if (result == 9) {
			int const action = menu.Show("Match Chat", {{1, "Write Message", 110, 155, 420},
				{2, AndroidMatchChatMuted ? "Unmute Chat" : "Mute Chat", 110, 205, 420},
				{3, "Report Chat", 110, 255, 420, !AndroidMatchChatHistory.empty()},
				{4, "Back", 220, 395, 200}});
			if (action == 2) AndroidMatchChatMuted = !AndroidMatchChatMuted;
			else if (action == 3) {
				auto const history = AndroidMatchChatHistory;
				Report_Chat(menu, history, "Match chat");
			}
			if (action != 1) continue;
			auto const message = Compose_Chat(menu, "Message everyone in the match");
			if (!message.empty() && GameActive) {
				Chat_Send(message.c_str(), ChatScopeType::Everyone);
				LogicalSurface = previous;
				return IDOK;
			}
		}
		else if (result == 3) {
			if (Save_Menu(menu, 2)) { LogicalSurface = HiddenSurface; return IDC_LOAD_GAME; }
		} else if (result == 4) {
			if (solo) Save_Menu(menu, 1);
			else { OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SAVEGAME)); LogicalSurface = previous; return IDC_SAVE_GAME; }
		} else if (result == 5) Save_Menu(menu, 3);
		else if (result == 6) {
			int const action = menu.Show("Abort Mission", {{1, "Abort Mission", 195, 150, 250},
				{2, Session.Type == GAME_NORMAL ? "Restart Mission" : "Surrender", 195, 205, 250,
					!PlayerPtr->IsDefeated && !PlayerPtr->IsToWin && !PlayerPtr->IsToLose && !PlayerPtr->IsToDie},
				{3, "Cancel", 195, 360, 250}}, {"Unsaved progress will be lost."});
			if ((action == 1 || action == 2) && menu.Confirm("Are you sure?", "Unsaved progress will be lost.")) {
				if (action == 1) Queue_Exit();
				else if (Session.Type == GAME_NORMAL) PlayerRestarts = true;
				else {
					Android_LAN_Mark_Surrender();
					OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::DESTRUCT));
				}
				LogicalSurface = previous;
				return IDCANCEL;
			}
		} else { LogicalSurface = previous; return IDOK; }
	}
}
namespace touch_shortcuts {
void Show_Tactical_Control_Help(){
    bool network=Session.Type!=GAME_NORMAL&&Session.Type!=GAME_SKIRMISH&&!Session.Play;
    Menu menu(network);auto* previous=LogicalSurface;
    Tactical_Guide(menu);LogicalSurface=previous;Map.Flag_To_Redraw(GS_REDRAW_ALL);
}
}
#endif
