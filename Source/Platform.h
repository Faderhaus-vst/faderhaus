#pragma once

#include <juce_core/juce_core.h>

/** Kleine Windows-Helfer, getrennt vom Rest, damit <windows.h> nur hier eingebunden wird. */
namespace Platform
{
    /** Verschlüsselt Text mit dem Windows-Benutzerkonto (DPAPI). Ergebnis ist Base64, leer bei Fehler. */
    juce::String protectString (const juce::String& plainText);

    /** Gegenstück zu protectString. Leer, wenn es nicht entschlüsselt werden kann. */
    juce::String unprotectString (const juce::String& base64);

    /** Prozess-ID der laufenden App. */
    int getProcessId();

    /** Millisekunden seit dem Start dieses Prozesses (Windows-Startzeit des Prozesses, nicht erst ab main). */
    double msSinceProcessStart();

    /** Produktversion aus der Versions-Ressource einer .exe/.dll/.vst3 ("1.2.0"), leer wenn keine. */
    juce::String getFileVersion (const juce::File& file);

    /** True, wenn die Datei gerade von einem Prozess benutzt wird (laufende .exe, geladenes Plugin). */
    bool isFileInUse (const juce::File& file);
}

namespace Platform
{
    /** Titelleiste nahtlos: Windows 11 färbt sie in der Hintergrundfarbe der App, ohne Titeltext und Symbol
        (die Fensterknöpfe bleiben nativ). Auf älterem Windows passiert nichts Sichtbares. */
    void setSeamlessCaption (void* hwnd, juce::uint32 backgroundArgb, juce::uint32 buttonArgb);
}

namespace Platform
{
    /** SID des angemeldeten Benutzers ("S-1-5-21-..."), leer bei Fehler. */
    juce::String currentUserSid();

    /** Startet exe mit Admin-Rechten (Windows fragt per UAC) und wartet. False, wenn abgelehnt oder Exit-Code != 0. */
    bool runElevatedAndWait (const juce::File& exe, const juce::String& arguments, int timeoutMs);

    /** Gibt dem Benutzer mit dieser SID Änderungsrechte auf den Ordner (inkl. Unterordner). Braucht Admin-Rechte. */
    bool grantUserModify (const juce::File& folder, const juce::String& sid);
}

#include <juce_graphics/juce_graphics.h>

namespace Platform
{
    /** Fenster-Symbole setzen: klein (Titelleiste/Vorschau in der Taskleiste, Alt+Tab) und groß (Taskleiste). */
    void setWindowIcons (void* hwnd, const juce::Image& smallIcon, const juce::Image& bigIcon);

    /** Taskleiste und Startmenü hell (true) oder dunkel? Unabhängig von der Farbe der Apps. */
    bool systemUsesLightTheme();
}

namespace Platform
{
    /** Verknüpfungen (Startmenü, Desktop, an die Taskleiste angeheftet), die auf oldTarget zeigen, auf newTarget umstellen.
        Im Startmenü und auf dem Desktop bekommt die Verknüpfung dabei den Namen newName.lnk. Gibt die Anzahl zurück. */
    int retargetShortcuts (const juce::File& oldTarget, const juce::File& newTarget, const juce::String& newName,
                           const juce::File& onlyInFolderForTesting = {});

    /** Verknüpfung anlegen (ersetzt eine vorhandene): Ziel, Arbeitsordner und Symbol = target (das Faderhaus-Symbol
        der exe, ausdrücklich gesetzt). */
    bool createShortcut (const juce::File& target, const juce::File& lnk, const juce::String& description);

    /** Verknüpfungen, die schon auf target zeigen: Symbol auf target setzen und alte Namen (oldNames.lnk) in
        newName.lnk umbenennen (Startmenü/Desktop; angeheftete behalten ihren Namen). Gibt die Anzahl geänderter zurück. */
    int refreshShortcuts (const juce::File& target, const juce::String& newName, const juce::StringArray& oldNames,
                          const juce::File& onlyInFolderForTesting = {});

    /** Ziel einer Verknüpfung (.lnk), leer wenn keine lesbare. */
    juce::File shortcutTarget (const juce::File& lnk);

    /** Download-Ordner des Benutzers (Windows-Bibliothek "Downloads", auch wenn verschoben). */
    juce::File downloadsFolder();

    /** Wartet, bis der Prozess mit dieser ID beendet ist (höchstens timeoutMs). */
    void waitForProcessExit (int processId, int timeoutMs);
}

/** Startzeiten messen: Faderhaus.exe --starttimes <datei> schreibt die Marken nach dem Start in die Datei.
    Ohne den Schalter landet nur "erstes Bild" im Protokoll. */
namespace starttime
{
    inline juce::StringArray marks;
    inline void mark (const juce::String& what)
    {
        marks.add (juce::String (Platform::msSinceProcessStart(), 0).paddedLeft (' ', 6) + " ms  " + what);
    }
}
