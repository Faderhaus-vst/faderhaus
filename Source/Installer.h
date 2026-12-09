#pragma once

#include "Catalog.h"

/** Erkennen, Installieren, Deinstallieren und Starten. Apps und Standalones unter %LOCALAPPDATA%\Programs,
    VST3-Plugins in den Standard-VST3-Ordner (C:\Program Files\Common Files\VST3\Faderhaus), den jede DAW
    von selbst durchsucht. Der Ordner wird einmalig mit Admin-Freigabe angelegt, danach geht alles ohne. */
namespace Installer
{
    enum class PartKind { app, vst3, standalone };

    struct Installed
    {
        juce::String version;        // höchste gefundene Version, leer = nicht installiert
        bool app = false, vst3 = false, standalone = false;
        bool vst3InOldFolder = false; // liegt noch im alten Ordner, den DAWs nicht durchsuchen
        bool vst3Legacy = false;      // nur unter früherem Namen/Ordner da (PB X.vst3, früherer VST3-Unterordner): ein Update ersetzt es
        bool programLegacy = false;   // Programm nur am früheren Ort (oldInstalls, z.B. Hummingbird\Hummingbird.exe): ein Update ersetzt es
        juce::File launchable;       // .exe zum Starten (App oder Standalone), sonst leer

        bool any() const noexcept    { return app || vst3 || standalone; }
    };

    struct Result
    {
        bool ok = true;
        juce::String error;
        static Result success()                       { return {}; }
        static Result failure (const juce::String& e) { return { false, e }; }
    };

    /** Für Tests: alle Zielordner unter diesem Ordner statt unter %LOCALAPPDATA%\Programs. */
    void setRootForTesting (const juce::File& root);

    juce::File getProgramsFolder();   // %LOCALAPPDATA%\Programs

    /** Wohin VST3-Plugins installiert werden: eingestellter Ordner oder der Standard. */
    juce::File getVst3Folder();
    juce::File getDefaultVst3Folder();    // C:\Program Files\Common Files\VST3\Faderhaus
    juce::File getLegacyVst3Folder();   // früherer Standard ...\früherer VST3-Unterordner (wird beim Installieren geleert)
    /** Frühere Programm-Orte eines Teils (oldInstalls), die es noch gibt, ohne das aktuelle Ziel. */
    std::vector<juce::File> legacyPrograms (const Product&, PartKind);

    /** Alte Bundles eines Produkts: frühere Namen (oldBundles) und frühere Ordner, ohne das aktuelle Ziel. */
    std::vector<juce::File> legacyVst3Bundles (const Product&);
    juce::File getOldVst3Folder();        // bis Version 2.0.5: %LOCALAPPDATA%\Programs\Common\VST3 (findet keine DAW)
    void setVst3Folder (const juce::File& folderOrEmptyForDefault);

    /** Kann Faderhaus ohne Admin-Rechte in den Ordner schreiben (legt ihn an, wenn möglich)? */
    bool canWriteTo (const juce::File& folder);

    /** Den VST3-Ordner einmalig mit Admin-Freigabe (UAC) anlegen und dem Benutzer Schreibrechte geben.
        Nicht auf dem Message-Thread (wartet auf das Fenster von Windows). */
    Result prepareVst3Folder();

    /** Bereits installierte Plugins aus dem alten Ordner in den VST3-Ordner verschieben. */
    Result moveFromOldVst3Folder (const std::vector<Product>&, int& moved);

    juce::File getTarget (const Product&, PartKind);
    const ProductPart& getPart (const Product&, PartKind);

    Installed detect (const Product&);

    /** Installiert einen Teil aus einer heruntergeladenen Release-Datei (.zip oder .exe). Nicht auf dem Message-Thread. */
    Result install (const Product&, PartKind, const juce::File& downloadedAsset);

    Result uninstall (const Product&);
    /** Nur einzelne Teile entfernen (z.B. die Standalone-Fassung, das VST3 bleibt). */
    Result uninstallParts (const Product&, std::vector<PartKind> kinds);

    /** Entfernt übrig gebliebene *.old-Dateien früherer Updates (z.B. wenn die alte .exe noch lief). */
    void cleanUpLeftovers (const std::vector<Product>&);
}
