/* title_strings.h  --  the pages for game files and language, in the language that is played.
 * Only the capitals, digits and punctuation that both menu fonts have. */
static const char *tr(const char *english, const char *french, const char *german) {
    switch (library_active_language()) {
    case LIB_FRENCH: return french;
    case LIB_GERMAN: return german;
    default: return english;
    }
}

/* What library.c says. */
static const char *translated(const char *english) {
    static const struct { const char *en, *fr, *de; } words[] = {
        { "ENGLISH", "ANGLAIS", "ENGLISCH" },
        { "FRENCH", "FRANCAIS", "FRANZOESISCH" },
        { "GERMAN", "ALLEMAND", "DEUTSCH" },
        { "UNKNOWN", "INCONNU", "UNBEKANNT" },
        { "IMPORT COMPLETE", "IMPORT TERMINE", "IMPORT ABGESCHLOSSEN" },
        { "ALREADY INSTALLED", "DEJA INSTALLE", "BEREITS INSTALLIERT" },
        { "ARCHIVED ONLY", "ARCHIVE UNIQUEMENT", "NUR ARCHIVIERT" },
        { "CANNOT READ FILE", "FICHIER ILLISIBLE", "DATEI NICHT LESBAR" },
        { "INCOMPLETE IMAGE", "IMAGE INCOMPLETE", "ABBILD UNVOLLSTAENDIG" },
        { "NOT A GAME DISC", "DISQUE NON RECONNU", "KEINE SPIELDISC" },
        { "UNPACK THE FILE FIRST", "DECOMPRESSEZ LE FICHIER", "DATEI ZUERST ENTPACKEN" },
        { "IMPORT FAILED", "ECHEC DE L IMPORT", "IMPORT FEHLGESCHLAGEN" },
        { "CHECKSUM FAILED", "SOMME DE CONTROLE INCORRECTE", "PRUEFSUMME FALSCH" },
        { "ALL FILES VERIFIED", "TOUS LES FICHIERS SONT INTACTS", "ALLE DATEIEN GEPRUEFT" },
        { "RESTART TO APPLY", "REDEMARREZ POUR APPLIQUER", "ZUM UEBERNEHMEN NEU STARTEN" },
        { "SELECTION SAVED", "CHOIX ENREGISTRE", "AUSWAHL GESPEICHERT" },
        { "CANNOT OPEN RECEIPT", "OUVERTURE DU RELEVE IMPOSSIBLE", "BELEG NICHT LESBAR" },
        { "INCOMPATIBLE RELEASE", "VERSION INCOMPATIBLE", "INKOMPATIBLE VERSION" },
        { "CANNOT SAVE SELECTION", "ENREGISTREMENT IMPOSSIBLE", "SPEICHERN FEHLGESCHLAGEN" },
    };
    unsigned i;
    if (library_active_language() == LIB_FRENCH || library_active_language() == LIB_GERMAN) {
        for (i = 0; i < sizeof(words) / sizeof(words[0]); i++) {
            if (!strcmp(english, words[i].en)) return tr(english, words[i].fr, words[i].de);
        }
    }
    return english;
}
