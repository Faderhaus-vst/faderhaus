#pragma once

#include "Shell.h"

/**
    Ebenen über dem Fenster (Alu-Look): Glocken-Fenster und Dialog liegen als Kinder im Fenster statt als eigene
    Fenster - so kommen sie auch mit ins Seitenbild (--snapshot) und folgen Hell/Dunkel ohne Umwege.
*/

//==============================================================================
/** Durchsichtige Fläche über dem ganzen Fenster: Klick daneben schließt; optional Scrim (Dialog). */
class OverlayLayer : public juce::Component
{
public:
    OverlayLayer (std::unique_ptr<juce::Component> content, bool withScrim);

    std::function<void()> onDismiss;
    void dismiss();

    /** Inhalt platzieren (in Koordinaten dieser Ebene). Ohne Angabe: zentriert. */
    void setContentBounds (juce::Rectangle<int> b) { contentBounds = b; resized(); }

    juce::Component* getContent() const { return content.get(); }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    std::unique_ptr<juce::Component> content;
    juce::Rectangle<int> contentBounds;
    bool scrim = false;
};

//==============================================================================
/** Rückfrage (460 breit): Kopf mit Kennstreifen + Titel + Schließen, Text, optional Pfade in dunkler Mulde,
    Hinweis, Knöpfe rechts. Der Fokus liegt auf der sicheren Aktion. */
class ConfirmDialog : public juce::Component
{
public:
    struct Options
    {
        juce::String title, message, note;
        std::vector<std::pair<juce::String, juce::String>> paths;   // Label, Pfad
        juce::String confirmText, cancelText { L ("Abbrechen", "Cancel") };
        bool dangerous = true;
        bool bodyIsList = false;   // Versionshinweise: Zeilen mit "•" als Liste
        juce::String checkText;    // optional: Häkchen unter dem Text (z.B. Desktop-Verknüpfung)
        bool checked = false;
        bool focusConfirm = false; // Fokus auf der Hauptaktion statt auf Abbrechen (Installieren)
    };

    explicit ConfirmDialog (Options);

    std::function<void (bool confirmed)> onResult;
    std::function<void()> onClose;   // Schließen-Knopf; ohne: wie Abbrechen
    bool isChecked() const { return checkBox.getToggleState(); }

    int getIdealHeight() const;
    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;

private:
    Options options;
    IconButton closeButton { L ("Schließen", "Close"), ds::Icon::close };
    juce::TextButton cancelButton, confirmButton;
    juce::ToggleButton checkBox;
};
