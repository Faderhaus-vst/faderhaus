#include "Overlay.h"

using namespace juce;

//==============================================================================
OverlayLayer::OverlayLayer (std::unique_ptr<Component> c, bool withScrim) : content (std::move (c)), scrim (withScrim)
{
    setWantsKeyboardFocus (true);
    setInterceptsMouseClicks (true, true);
    addAndMakeVisible (*content);
}

void OverlayLayer::dismiss()
{
    if (onDismiss)
    {
        auto fn = onDismiss;   // kann diese Ebene löschen
        fn();
    }
}

void OverlayLayer::paint (Graphics& g)
{
    if (scrim)
        g.fillAll (pb::T().scrim);

    // Schatten und Rand der Fläche (der Inhalt selbst kann nicht über seinen Rand hinaus zeichnen)
    const bool dialog = dynamic_cast<ConfirmDialog*> (content.get()) != nullptr;
    pb::paint::surface (g, content->getBounds().toFloat(), dialog ? pb::M::dialogRadius : pb::M::popoverRadius,
                        dialog ? pb::paint::Elevation::dialog : pb::paint::Elevation::popover);
}

void OverlayLayer::resized()
{
    if (! contentBounds.isEmpty())
        content->setBounds (contentBounds);
    else
        content->setBounds (content->getBounds().withCentre (getLocalBounds().getCentre()));
}

void OverlayLayer::mouseDown (const MouseEvent& e)
{
    if (! content->getBounds().contains (e.getPosition()))
        dismiss();
}

bool OverlayLayer::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::escapeKey)
    {
        dismiss();
        return true;
    }
    return false;
}

//==============================================================================
namespace
{
    constexpr int bodyWidth = pb::M::dialogW - 2 * pb::M::dialogPad;
    const auto messageFont() { return pb::sans (14.0f); }
    constexpr int pathRowH = 20, pathPadY = 9;
}

ConfirmDialog::ConfirmDialog (Options o) : options (std::move (o))
{
    addAndMakeVisible (closeButton);
    closeButton.setIconSize (16.0f);
    closeButton.onClick = [this] { if (onClose) onClose(); else if (onResult) onResult (false); };

    cancelButton.setButtonText (options.cancelText);
    ds::makeSecondary (cancelButton);
    cancelButton.onClick = [this] { if (onResult) onResult (false); };
    cancelButton.setWantsKeyboardFocus (true);
    addAndMakeVisible (cancelButton);

    if (options.confirmText.isNotEmpty())
    {
        confirmButton.setButtonText (options.confirmText);
        if (options.dangerous) ds::makeNegative (confirmButton); else ds::makePrimary (confirmButton);
        confirmButton.onClick = [this] { if (onResult) onResult (true); };
        addAndMakeVisible (confirmButton);
    }

    if (options.checkText.isNotEmpty())
    {
        checkBox.setButtonText (options.checkText);
        checkBox.setToggleState (options.checked, dontSendNotification);
        addAndMakeVisible (checkBox);
    }

    setSize (pb::M::dialogW, getIdealHeight());
}

void ConfirmDialog::parentHierarchyChanged()
{
    // Fokus auf der sicheren Aktion
    if (isShowing())
        MessageManager::callAsync ([sp = SafePointer<ConfirmDialog> (this)] { if (sp != nullptr && sp->isShowing()) (sp->options.focusConfirm && sp->confirmButton.isVisible() ? sp->confirmButton : sp->cancelButton).grabKeyboardFocus(); });
}

int ConfirmDialog::getIdealHeight() const
{
    float h = (float) pb::M::dialogHeadH + 1.0f + 16.0f;
    h += pb::wrappedHeight (options.message, messageFont(), (float) bodyWidth);
    if (! options.paths.empty())
        h += 14.0f + (float) (pathPadY * 2 + pathRowH * (int) options.paths.size());
    if (options.note.isNotEmpty())
        h += 14.0f + pb::wrappedHeight (options.note, messageFont(), (float) bodyWidth);
    if (options.checkText.isNotEmpty())
        h += 14.0f + (float) pb::M::toggleH;
    h += 18.0f + (float) pb::M::btnH + 18.0f;
    return (int) std::ceil (h);
}

void ConfirmDialog::resized()
{
    auto r = getLocalBounds();
    auto head = r.removeFromTop (pb::M::dialogHeadH).reduced (12, 0);
    closeButton.setBounds (head.removeFromRight (pb::M::iconBtnSmall).withSizeKeepingCentre (pb::M::iconBtnSmall, pb::M::iconBtnSmall));

    auto foot = r.removeFromBottom (pb::M::btnH + 18).withTrimmedBottom (18).reduced (pb::M::dialogPad, 0);
    for (auto* b : { &confirmButton, &cancelButton })
        if (b->isVisible())
        {
            const int w = jmax (90, pb::idealButtonWidth (*b) + 12);
            b->setBounds (foot.removeFromRight (w));
            foot.removeFromRight (10);
        }

    if (checkBox.isVisible())
    {
        const int y = foot.getY() - 18 - pb::M::toggleH;
        checkBox.setBounds (pb::M::dialogPad, y, bodyWidth, pb::M::toggleH);
    }
}

void ConfirmDialog::paint (Graphics& g)
{
    const auto& t = pb::T();
    auto r = getLocalBounds().toFloat();
    pb::paint::surface (g, r, pb::M::dialogRadius, pb::paint::Elevation::dialog);

    // Kopf
    auto head = r.removeFromTop ((float) pb::M::dialogHeadH).reduced (16.0f, 0.0f);
    g.setColour (options.dangerous ? t.statusErr : t.accent);
    g.fillRoundedRectangle (head.getX(), head.getCentreY() - 10.0f, 4.0f, 20.0f, 2.0f);
    head.removeFromLeft (16.0f);
    head.removeFromRight ((float) pb::M::iconBtnSmall + 4.0f);
    g.setColour (t.alu.textTitle);
    g.setFont (Font (pb::sans (17.0f, ds::Weight::extraBold)));
    g.drawText (options.title, head, Justification::centredLeft, true);

    g.setColour (t.hairLo);
    g.fillRect (r.removeFromTop (1.0f));

    auto body = r.reduced ((float) pb::M::dialogPad, 0.0f).withTrimmedTop (16.0f);
    body.removeFromTop (pb::drawWrapped (g, options.message, messageFont(), t.alu.textTitle, body));

    if (! options.paths.empty())
    {
        body.removeFromTop (14.0f);
        auto well = body.removeFromTop ((float) (pathPadY * 2 + pathRowH * (int) options.paths.size()));
        pb::paint::well (g, well, 8.0f);
        auto rows = well.reduced (18.0f, (float) pathPadY);
        for (auto& [label, path] : options.paths)
        {
            auto row = rows.removeFromTop ((float) pathRowH);
            g.setColour (t.alu.scale);
            g.setFont (Font (pb::sans (12.5f, ds::Weight::medium, false, 0.02f)));
            g.drawText (pb::upper (label), row.removeFromLeft (110.0f), Justification::centredLeft);
            g.setColour (t.alu.readout);
            g.setFont (Font (pb::sans (13.0f, ds::Weight::medium)));
            g.drawText (path, row, Justification::centredRight, true);
        }
    }

    if (options.note.isNotEmpty())
    {
        body.removeFromTop (14.0f);
        pb::drawWrapped (g, options.note, messageFont(), t.textBody, body);
    }
}
