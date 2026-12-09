#include "SelfInstall.h"
#include "Platform.h"
#include "GitHub.h"
#include "Lang.h"

using namespace juce;

namespace SelfInstall
{
    namespace
    {
        const char* const uninstallKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Faderhaus\\";

        File powershell()
        {
            return File::getSpecialLocation (File::windowsSystemDirectory).getChildFile ("WindowsPowerShell\\v1.0\\powershell.exe");
        }

        String psQuote (const String& s) { return "'" + s.replace ("'", "''") + "'"; }

        /** Ohne Datei: notInstalled; ohne lesbare Version: wie älter (ersetzen). */
        Situation compare (const String& ownVersion, bool installedExists, const String& installedVersion)
        {
            if (! installedExists)
                return Situation::notInstalled;
            if (installedVersion.isEmpty())
                return Situation::replaceOlder;
            const int c = GitHub::compareVersions (ownVersion, installedVersion);
            return c > 0 ? Situation::replaceOlder : c == 0 ? Situation::sameVersion : Situation::installedIsNewer;
        }
    }

    Paths Paths::real()
    {
        Paths p;
        p.programs  = File::getSpecialLocation (File::windowsLocalAppData).getChildFile ("Programs");
        p.startMenu = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Microsoft\\Windows\\Start Menu\\Programs");
        p.desktop   = File::getSpecialLocation (File::userDesktopDirectory);
        return p;
    }

    Paths Paths::forTesting (const File& root)
    {
        Paths p;
        p.programs  = root.getChildFile ("Programs");
        p.startMenu = root.getChildFile ("StartMenu");
        p.desktop   = root.getChildFile ("Desktop");
        p.registry  = false;
        return p;
    }

    File installedExe (const Paths& p) { return p.programs.getChildFile ("Faderhaus").getChildFile ("Faderhaus.exe"); }

    bool isInstalledCopy (const File& exe, const Paths& p) { return exe == installedExe (p); }

    Situation classify (const File& exe, const String& ownVersion, const Paths& p)
    {
        if (isInstalledCopy (exe, p))
            return Situation::isInstalled;
        const auto target = installedExe (p);
        return compare (ownVersion, target.existsAsFile(), target.existsAsFile() ? Platform::getFileVersion (target) : String());
    }

    String install (const File& exe, bool desktopShortcut, const String& version, const Paths& p)
    {
        const auto target = installedExe (p);
        if (! target.getParentDirectory().createDirectory().wasOk())
            return L ("Ordner konnte nicht angelegt werden: ", "Could not create the folder: ") + target.getParentDirectory().getFullPathName();

        // Ersetzen wie beim Selbst-Update: alte Fassung erst beiseite, damit nichts halb überschrieben ist
        const auto old = target.getSiblingFile ("Faderhaus.old.exe");
        old.deleteFile();
        if (target.existsAsFile() && ! target.moveFileTo (old))
            return L ("Die installierte Fassung läuft noch oder ist gesperrt.", "The installed version is still running or locked.");

        if (! exe.copyFileTo (target))
        {
            if (old.existsAsFile())
                old.moveFileTo (target);
            return L ("Kopieren fehlgeschlagen nach ", "Copying failed to ") + target.getFullPathName();
        }
        old.deleteFile();   // klappt nicht, solange sie läuft - dann räumt der nächste Start auf

        createShortcut (startMenuShortcut (p), target);
        if (desktopShortcut)
            createShortcut (SelfInstall::desktopShortcut (p), target);

        // Verknüpfungen auf die heruntergeladene Datei (z.B. angeheftet) zeigen ab jetzt auf die installierte
        if (p.registry)
            Platform::retargetShortcuts (exe, target, "Faderhaus");

        if (p.registry)
            writeUninstallEntry (target, version);
        return {};
    }

    File startMenuShortcut (const Paths& p) { return p.startMenu.getChildFile ("Faderhaus.lnk"); }
    File desktopShortcut (const Paths& p)   { return p.desktop.getChildFile ("Faderhaus.lnk"); }

    bool shortcutPointsTo (const File& lnk, const File& target)
    {
        return lnk.existsAsFile() && Platform::shortcutTarget (lnk) == target;
    }

    bool createShortcut (const File& lnk, const File& target)
    {
        return Platform::createShortcut (target, lnk, "Faderhaus");
    }

    bool removeShortcut (const File& lnk, const File& target)
    {
        return shortcutPointsTo (lnk, target) && lnk.deleteFile();
    }

    int refreshShortcuts (const File& installed)
    {
        return Platform::refreshShortcuts (installed, "Faderhaus", { "Patchbay", "Plugin Launcher", "PluginLauncher" });
    }

    void writeUninstallEntry (const File& installed, const String& version)
    {
        const String k (uninstallKey);
        const auto exePath = installed.getFullPathName();
        WindowsRegistry::setValue (k + "DisplayName", "Faderhaus");
        WindowsRegistry::setValue (k + "DisplayVersion", version);
        WindowsRegistry::setValue (k + "Publisher", "Faderhaus");
        WindowsRegistry::setValue (k + "DisplayIcon", exePath + ",0");
        WindowsRegistry::setValue (k + "InstallLocation", installed.getParentDirectory().getFullPathName());
        WindowsRegistry::setValue (k + "UninstallString", "\"" + exePath + "\" --uninstall");
        WindowsRegistry::setValue (k + "URLInfoAbout", "https://github.com/Faderhaus-vst/faderhaus");
        WindowsRegistry::setValue (k + "NoModify", (uint32) 1);
        WindowsRegistry::setValue (k + "NoRepair", (uint32) 1);
        WindowsRegistry::setValue (k + "EstimatedSize", (uint32) jmax ((int64) 1, installed.getSize() / 1024));
    }

    bool hasUninstallEntry()
    {
        return WindowsRegistry::valueExists (String (uninstallKey) + "DisplayName");
    }

    void removeApp (const File& installed, const Paths& p)
    {
        for (auto* folder : { &p.startMenu, &p.desktop })
        {
            const auto link = folder->getChildFile ("Faderhaus.lnk");
            if (Platform::shortcutTarget (link) == installed)
                link.deleteFile();
        }

        if (p.registry)
            WindowsRegistry::deleteKey (String (uninstallKey).dropLastCharacters (1));

        // Nur den eigenen Ordner "Faderhaus" löschen, nie einen anderen Pfad
        const auto folder = installed.getParentDirectory();
        if (folder.getFileName() != "Faderhaus" || folder.getParentDirectory() != p.programs)
            return;

        const auto cmd = "-NoProfile -WindowStyle Hidden -Command \"Wait-Process -Id " + String (Platform::getProcessId())
                       + " -Timeout 30 -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 300; Remove-Item -LiteralPath "
                       + psQuote (folder.getFullPathName()) + " -Recurse -Force -ErrorAction SilentlyContinue\"";
        powershell().startAsProcess (cmd);
    }

    bool startAfterExit (const File& exe, const String& args)
    {
        auto cmd = "-NoProfile -WindowStyle Hidden -Command \"Wait-Process -Id " + String (Platform::getProcessId())
                 + " -Timeout 30 -ErrorAction SilentlyContinue; Start-Process -FilePath " + psQuote (exe.getFullPathName());
        if (args.isNotEmpty())
            cmd << " -ArgumentList " << psQuote (args.replace ("\"", "\\\""));
        cmd << "\"";
        return powershell().startAsProcess (cmd);
    }

    bool isInDownloads (const File& f)
    {
        return f.isAChildOf (Platform::downloadsFolder());
    }

    bool runSelfTest (const File& exe, const String& version, const File& dir)
    {
        String report;
        bool allOk = true;
        const auto check = [&] (bool ok, const String& what)
        {
            report << (ok ? "[ OK ] " : "[FAIL] ") << what << "\n";
            allOk = allOk && ok;
        };

        dir.deleteRecursively();
        dir.createDirectory();
        const auto p = Paths::forTesting (dir);
        const auto download = dir.getChildFile ("Downloads").getChildFile ("Faderhaus.exe");
        download.getParentDirectory().createDirectory();
        exe.copyFileTo (download);
        const auto target = installedExe (p);

        // Entscheidungen
        check (classify (download, version, p) == Situation::notInstalled, "nichts installiert -> Dialog");
        check (compare ("2.1.1", true, "2.1.0") == Situation::replaceOlder, "2.1.1 über 2.1.0 -> ersetzen ohne Frage");
        check (compare ("2.1.1", true, "2.1.1") == Situation::sameVersion, "gleiche Version -> installierte starten");
        check (compare ("2.1.0", true, "2.2.0") == Situation::installedIsNewer, "installierte neuer -> nachfragen");
        check (compare ("2.1.1", true, "") == Situation::replaceOlder, "installierte ohne Version -> ersetzen");

        // Installieren ohne Desktop-Verknüpfung
        const auto err = install (download, false, version, p);
        check (err.isEmpty(), "installieren: " + (err.isEmpty() ? String ("ok") : err));
        check (target.existsAsFile() && target.getSize() == download.getSize(), "exe am festen Ort");
        check (download.existsAsFile(), "heruntergeladene Datei bleibt");
        const auto menuLink = p.startMenu.getChildFile ("Faderhaus.lnk");
        check (Platform::shortcutTarget (menuLink) == target, "Startmenü-Eintrag zeigt auf die installierte exe");
        check (! p.desktop.getChildFile ("Faderhaus.lnk").exists(), "ohne Häkchen keine Desktop-Verknüpfung");
        check (isInstalledCopy (target, p) && classify (target, version, p) == Situation::isInstalled, "installierte Kopie erkannt");
        check (classify (download, version, p) == Situation::sameVersion, "Download gleicher Version -> nur starten");

        // Ältere installierte Fassung (ohne Versions-Ressource) wird ersetzt, mit Desktop-Verknüpfung
        target.replaceWithText ("alt");
        check (classify (download, version, p) == Situation::replaceOlder, "alte Datei am festen Ort -> ersetzen");
        check (install (download, true, version, p).isEmpty() && target.getSize() == download.getSize(), "ersetzt");
        check (! target.getSiblingFile ("Faderhaus.old.exe").exists(), "keine .old.exe übrig");
        const auto deskLink = p.desktop.getChildFile ("Faderhaus.lnk");
        check (Platform::shortcutTarget (deskLink) == target, "Desktop-Verknüpfung mit Häkchen");

        // Alte Verknüpfung (Name Patchbay, ohne eigenes Symbol) wird zu Faderhaus mit Symbol; danach nichts mehr zu tun
        {
            const auto links = dir.getChildFile ("Alt");
            links.createDirectory();
            target.createShortcut ("Patchbay", links.getChildFile ("Patchbay.lnk"));   // JUCE: ohne Symbol-Ort
            const int first = Platform::refreshShortcuts (target, "Faderhaus", { "Patchbay", "Plugin Launcher" }, links);
            const int second = Platform::refreshShortcuts (target, "Faderhaus", { "Patchbay", "Plugin Launcher" }, links);
            check (first == 1 && second == 0 && links.getChildFile ("Faderhaus.lnk").existsAsFile() && ! links.getChildFile ("Patchbay.lnk").exists(),
                   "alte Verknüpfung umbenannt und mit Faderhaus-Symbol (" + String (first) + "/" + String (second) + ")");
        }

        // Einstellungen: Desktop-Verknüpfung entfernen und wieder anlegen
        check (removeShortcut (deskLink, target) && ! deskLink.exists(), "Einstellungen: Desktop-Verknüpfung entfernt");
        check (! removeShortcut (deskLink, download), "Entfernen nur, wenn sie auf diese exe zeigt");
        check (createShortcut (deskLink, target) && shortcutPointsTo (deskLink, target), "Einstellungen: Desktop-Verknüpfung angelegt");

        // Fremde Verknüpfung gleichen Namens bleibt beim Entfernen
        const auto other = dir.getChildFile ("Fremd.exe");
        other.replaceWithText ("x");
        const auto otherLink = p.desktop.getChildFile ("Fremd").getChildFile ("Faderhaus.lnk");
        otherLink.getParentDirectory().createDirectory();
        other.createShortcut ("Fremd", otherLink);

        // Entfernen: Verknüpfungen weg (Ordner löscht die PowerShell erst nach Prozessende - hier nicht abwarten)
        Paths noDelete = p;
        noDelete.programs = dir.getChildFile ("nicht-hier");   // Sicherung greift: Ordner bleibt
        removeApp (target, noDelete);
        check (! menuLink.exists() && ! deskLink.exists(), "Entfernen: Startmenü und Desktop sauber");
        check (otherLink.exists(), "fremde Verknüpfung unberührt");
        check (target.existsAsFile(), "Sicherung: fremder Programme-Ordner wird nie gelöscht");

        check (! isInDownloads (target), "installierte exe liegt nicht in Downloads");
        check (isInDownloads (Platform::downloadsFolder().getChildFile ("Faderhaus.exe")), "Downloads erkannt");

        report << (allOk ? "\nALLES OK\n" : "\nFEHLER\n");
        dir.getChildFile ("installtest.txt").replaceWithText (report);
        return allOk;
    }
}
