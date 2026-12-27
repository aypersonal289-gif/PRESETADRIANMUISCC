#include "PluginEditor.h"
#include "Presets/PresetManager.h"
#include <BinaryData.h>
using namespace adm;
static constexpr int W = 1536, H = 1024;

Content::Content (AdmProcessor& pr) : p (pr), graph (pr)
{
    auto& s = p.state;
    header = juce::ImageCache::getFromMemory (BinaryData::header_png, BinaryData::header_pngSize);
    button ("Undo",  { 1110, 8, 80, 32 }, [this] { p.undo.undo(); });
    button ("Redo",  { 1196, 8, 80, 32 }, [this] { p.undo.redo(); });
    button ("Reset", { 1282, 8, 80, 32 }, [this] { p.undo.beginNewTransaction(); Presets::reset (p.state); });
    add (new Toggle (s, "bypass", "Bypass"), { 1368, 8, 150, 32 });
    // Afinador
    add (new Toggle (s, "tunerOn", "Auto"), { 55, 522, 84, 40 });
    add (new Choice (s, "scale"), { 162, 522, 126, 40 });
    button ("...", { 268, 232, 42, 30 }, [this] { advanced ("AFINADOR", { "key", "scale", "speed", "sens", "human", "ref" }); });
    // Ecualizador
    addAndMakeVisible (graph); graph.setBounds (414, 281, 458, 216);
    add (new Toggle (s, "eqOn", "ON"), { 350, 233, 52, 30 });
    button ("Pro Q", { 358, 547, 126, 38 }, [this] { advanced ("ECUALIZADOR", { "hp", "lp", "f1", "q1", "f2", "q2", "f3", "q3", "f4", "q4" }); });
    int x = 508; const char* ids[] = { "g1", "g2", "g3", "g4" }; const char* names[] = { "Low", "Mid", "High", "Air" };
    for (int i = 0; i < 4; ++i, x += 94) add (new Knob (s, ids[i], names[i]), { x, 525, 66, 84 });
    // Compresor
    add (new Toggle (s, "compOn", "ON"), { 910, 233, 46, 30 });
    button ("...", { 1160, 233, 42, 30 }, [this] { advanced ("COMPRESOR", { "thr", "ratio", "att", "rel", "knee", "makeup" }); });
    add (new Knob (s, "thr", "", true), { 970, 276, 174, 174 });
    add (new Knob (s, "ratio", "Ratio"), { 924, 444, 78, 108 });
    add (new Knob (s, "att", "Attack"), { 1021, 444, 78, 108 });
    add (new Knob (s, "rel", "Release"), { 1118, 444, 78, 108 });
    knee = button ("Soft Knee", { 990, 566, 136, 34 }, [this] {
        const bool soft = p.state.getRawParameterValue ("knee")->load() > 0.5f;
        p.undo.beginNewTransaction(); Presets::set (p.state, "knee", soft ? 0.f : 6.f); });
    // De-Esser
    add (new Toggle (s, "deOn", "ON"), { 1240, 235, 46, 30 });
    button ("...", { 1462, 235, 42, 30 }, [this] { advanced ("DE-ESSER", { "deThr", "deFreq", "deRange", "deAmt", "deListen" }); });
    add (new Knob (s, "deThr", "", true), { 1282, 278, 174, 174 });
    add (new Knob (s, "deFreq", "Freq"), { 1262, 444, 80, 110 });
    add (new Knob (s, "deRange", "Range"), { 1401, 444, 80, 110 });
    add (new Toggle (s, "deListen", "Listen"), { 1312, 567, 118, 34 });
    // Reverb
    add (new Knob (s, "rvMix", "Mix"), { 298, 666, 112, 124 });
    add (new Knob (s, "rvPre", "Pre-Delay"), { 56, 788, 80, 88 });
    add (new Knob (s, "rvDecay", "Decay"), { 185, 788, 80, 88 });
    add (new Knob (s, "rvHi", "High Cut"), { 317, 788, 80, 88 });
    add (new Choice (s, "rvType"), { 118, 885, 158, 34 });
    add (new Toggle (s, "rvOn", "ON"), { 299, 885, 72, 32 });
    button ("...", { 390, 636, 42, 30 }, [this] { advanced ("REVERB", { "rvType", "rvMix", "rvPre", "rvDecay", "rvHi", "rvLo" }); });
    // Delay
    add (new Knob (s, "dlMix", "Mix"), { 721, 666, 112, 124 });
    divKnob  = add (new Knob (s, "dlDiv", "Time"), { 483, 788, 74, 88 });
    timeKnob = add (new Knob (s, "dlTime", "Time"), { 483, 788, 74, 88 });
    add (new Knob (s, "dlFb", "Feedback"), { 582, 788, 80, 88 });
    add (new Knob (s, "dlLo", "Low Cut"), { 678, 788, 80, 88 });
    add (new Knob (s, "dlHi", "High Cut"), { 772, 788, 80, 88 });
    add (new Choice (s, "dlMode"), { 552, 885, 158, 34 });
    add (new Toggle (s, "dlOn", "ON"), { 735, 885, 72, 32 });
    button ("...", { 806, 636, 42, 30 }, [this] { advanced ("DELAY", { "dlMode", "dlSync", "dlDiv", "dlTime", "dlFb", "dlMix", "dlLo", "dlHi" }); });
    // Excitadores
    add (new Knob (s, "exAmt", "Amount"), { 1091, 668, 112, 140 });
    const char* modes[] = { "Warm", "Bright", "Air" };
    for (int i = 0; i < 3; ++i)
        button (modes[i], { 934 + i * 80, 824, 78, 38 }, [this, i] { p.undo.beginNewTransaction(); Presets::set (p.state, "exMode", (float) i); })->setComponentID ("mode" + juce::String (i));
    add (new Toggle (s, "exOn", "ON"), { 1127, 885, 72, 32 });
    button ("...", { 1170, 636, 42, 30 }, [this] { advanced ("EXCITADORES", { "exMode", "exAmt", "exInt", "exFreq", "exMix" }); });
    // Master
    add (new Knob (s, "output", "Output"), { 1278, 682, 134, 174 });
    add (new Toggle (s, "limOn", "Limiter"), { 1314, 879, 114, 36 });
    button ("...", { 1464, 636, 42, 30 }, [this] { advanced ("MASTER", { "inGain", "output", "limOn" }); });
    // Barra inferior
    presetButton = button (presetName, { 30, 960, 246, 42 }, [this] { presetMenu(); });
    button ("Save Preset", { 1228, 960, 134, 42 }, [this] { saveDialog(); });
    button ("Load Preset", { 1374, 960, 132, 42 }, [this] { loadDialog(); });
    setSize (W, H);
    startTimerHz (30);
}
juce::TextButton* Content::button (const juce::String& t, juce::Rectangle<int> r, std::function<void()> fn)
{
    auto* b = add (new juce::TextButton (t), r); b->onClick = std::move (fn); return b;
}
void Content::advanced (const juce::String& title, const juce::StringArray& ids)
{
    overlay = std::make_unique<Advanced> (p.state, title, ids);
    addAndMakeVisible (*overlay);
    overlay->setBounds (getLocalBounds().withSizeKeepingCentre (740, 560));
}
void Content::presetMenu()
{
    juce::PopupMenu m, del;
    m.addSectionHeader ("PRESET ADRIANMUISC FACTORY PRESETS");
    for (int i = 0; i < 10; ++i) m.addItem (1 + i, factory[i].name);
    const auto files = Presets::folder().findChildFiles (juce::File::findFiles, false, "*.admpreset");
    m.addSectionHeader ("MIS PRESETS");
    for (int i = 0; i < files.size(); ++i) { m.addItem (100 + i, files[i].getFileNameWithoutExtension()); del.addItem (1000 + i, files[i].getFileNameWithoutExtension()); }
    m.addSubMenu ("Eliminar preset", del, files.size() > 0);
    juce::Component::SafePointer<Content> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton), [safe, files] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r >= 1000) { files[r - 1000].moveToTrash(); return; }
        safe->p.undo.beginNewTransaction();
        if (r >= 100) { if (! Presets::load (safe->p.state, files[r - 100])) return; safe->presetName = files[r - 100].getFileNameWithoutExtension(); }
        else { Presets::loadFactory (safe->p.state, r - 1); safe->presetName = factory[r - 1].name; }
        safe->presetButton->setButtonText (safe->presetName);
    });
}
void Content::saveDialog()
{
    chooser = std::make_unique<juce::FileChooser> ("Guardar preset", Presets::folder(), "*.admpreset");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& c)
        {
            auto f = c.getResult(); if (f == juce::File()) return;
            f = f.withFileExtension ("admpreset");
            if (Presets::save (p.state, f)) presetButton->setButtonText (presetName = f.getFileNameWithoutExtension());
        });
}
void Content::loadDialog()
{
    chooser = std::make_unique<juce::FileChooser> ("Cargar preset", Presets::folder(), "*.admpreset");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& c)
        {
            const auto f = c.getResult(); if (f == juce::File()) return;
            p.undo.beginNewTransaction();
            if (Presets::load (p.state, f)) presetButton->setButtonText (presetName = f.getFileNameWithoutExtension());
        });
}
void Content::timerCallback()
{
    auto v = [this] (const char* id) { return p.state.getRawParameterValue (id)->load(); };
    const bool sync = v ("dlSync") > 0.5f;
    divKnob->setVisible (sync); timeKnob->setVisible (! sync);
    knee->setToggleState (v ("knee") > 0.5f, juce::dontSendNotification);
    for (auto* c : owned)
        if (c->getComponentID().startsWith ("mode"))
            static_cast<juce::Button*> (c)->setToggleState (c->getComponentID().getTrailingIntValue() == (int) v ("exMode"), juce::dontSendNotification);
    repaint();
}
void Content::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff08070f));
    g.drawImageAt (header, 0, 48);
    g.setColour (text); g.setFont (font (22.f));
    g.drawText ("PRESET ADRIANMUISC  [VST3]", 30, 8, 420, 32, juce::Justification::centredLeft);
    // corrige el rótulo "PRESET" ilegible de la imagen original
    g.setColour (juce::Colour (0xff0a0818)); g.fillRect (656, 84, 200, 21);
    g.setColour (text); g.setFont (font (23.f, true).withExtraKerningFactor (0.5f));
    g.drawText ("PRESET", 656, 83, 210, 23, juce::Justification::centred);

    auto panel = [&g] (int x, int y, int w, int h, const char* title)
    {
        const juce::Rectangle<float> r ((float) x, (float) y, (float) w, (float) h);
        g.setGradientFill ({ juce::Colour (0xff17142a), r.getX(), r.getY(), juce::Colour (0xff08070f), r.getX(), r.getBottom(), false });
        g.fillRoundedRectangle (r, 14.f);
        g.setColour (line); g.drawRoundedRectangle (r, 14.f, 2.f);
        g.setColour (text); g.setFont (font (23.f, true)); g.drawText (title, x, y + 8, w, 30, juce::Justification::centred);
    };
    panel (18, 225, 302, 380, "AFINADOR"); panel (336, 225, 549, 385, "ECUALIZADOR"); panel (900, 225, 313, 385, "COMPRESOR");
    panel (1228, 227, 287, 383, "DEESER"); panel (18, 628, 423, 302, "REVERB"); panel (456, 628, 402, 302, "DELAY");
    panel (872, 628, 350, 302, "EXCITADORES"); panel (1240, 628, 275, 302, "MASTER");

    // Afinador: aro con desviación en cents
    const float cx = 170, cy = 388, r = 106, cents = p.tuner.cents.load(), hz = p.tuner.hz.load();
    const int note = p.tuner.note.load();
    const bool tuned = note >= 0 && std::abs (cents) < 10.f;
    juce::Path ring; ring.addCentredArc (cx, cy, r, r, 0, -2.4f, 2.4f, true);
    g.setColour (cyan.withAlpha (0.25f)); g.strokePath (ring, juce::PathStrokeType (15.f));
    g.setColour (cyan); g.strokePath (ring, juce::PathStrokeType (6.f));
    const float a = juce::jlimit (-50.f, 50.f, cents) / 50.f * 2.4f;
    g.setColour (tuned ? green : gold);
    if (note >= 0) g.fillEllipse (cx + std::sin (a) * r - 9, cy - std::cos (a) * r - 9, 18, 18);
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    g.setColour (cyan); g.setFont (font (82.f, true)); g.drawText (note < 0 ? "-" : names[note], 90, 340, 160, 80, juce::Justification::centred);
    g.setColour (text); g.setFont (font (22.f));
    g.drawText (juce::String (note < 0 ? p.state.getRawParameterValue ("ref")->load() : hz, 1) + " Hz", 90, 422, 160, 28, juce::Justification::centred);
    g.setFont (font (18.f)); g.drawText (juce::String::fromUTF8 ("-50\xc2\xa2"), 32, 472, 60, 24, juce::Justification::left);
    g.drawText (juce::String::fromUTF8 ("+50\xc2\xa2"), 246, 472, 60, 24, juce::Justification::right);

    // Ejes del EQ
    g.setFont (font (15.f));
    for (int d = -12; d <= 12; d += 6) g.drawText ((d > 0 ? "+" : "") + juce::String (d) + " dB", 344, (int) (281 + 216 * (0.5f - (float) d / 26.f)) - 9, 62, 18, juce::Justification::right);
    for (auto f : { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 })
        g.drawText (f >= 1000 ? juce::String (f / 1000) + "k" : juce::String (f), 414 + (int) (std::log ((float) f / 20.f) / std::log (1000.f) * 458.f) - 22, 500, 44, 18, juce::Justification::centred);

    // Reducción de ganancia
    auto grBar = [&g] (int x, float db)
    {
        g.setColour (juce::Colour (0xff211d38)); g.fillRect (x, 290, 9, 140);
        g.setColour (gold); g.fillRect (x, 290, 9, (int) (juce::jlimit (0.f, 24.f, db) / 24.f * 140.f));
        g.setColour (text); g.setFont (font (12.f)); g.drawText ("GR", x - 8, 432, 26, 14, juce::Justification::centred);
    };
    grBar (922, p.comp.gr.load()); grBar (1242, p.deesser.gr.load());

    // Ilustraciones: sala, nota musical y diamante
    g.setColour (juce::Colour (0xff1c1040)); g.fillRect (34, 676, 238, 106);
    g.setColour (purple.withAlpha (0.7f));
    for (int i = 0; i < 5; ++i) { g.drawLine (34, 782, 100, 735, 1.f); g.drawRect (100 - i * 16, 705 - i * 7, 106 + i * 32, 30 + i * 17, 1); }
    g.setFont (font (70.f)); g.drawText (juce::String::fromUTF8 ("\xe2\x99\xab"), 560, 685, 120, 90, juce::Justification::centred);
    juce::Path gem; gem.startNewSubPath (966, 712); gem.lineTo (1026, 712); gem.lineTo (1042, 732); gem.lineTo (996, 782); gem.lineTo (950, 732); gem.closeSubPath();
    g.setGradientFill ({ cyan, 950, 712, blue, 1040, 782, false }); g.fillPath (gem);

    // Medidores LED entrada / salida
    const float peak[] = { p.inPeak.load(), p.outPeak.load() };
    for (int m = 0; m < 2; ++m)
    {
        const float db = juce::Decibels::gainToDecibels (peak[m], -60.f);
        for (int i = 0; i < 16; ++i)
        {
            const float th = -48.f + 3.2f * (float) i;
            const auto col = i > 13 ? juce::Colours::red : (i > 9 ? gold : green);
            g.setColour (db >= th ? col : col.withAlpha (0.12f));
            g.fillRect (1445 + m * 30, 862 - i * 11, 20, 8);
        }
        g.setColour (text); g.setFont (font (12.f)); g.drawText (m == 0 ? "IN" : "OUT", 1440 + m * 30, 874, 30, 14, juce::Justification::centred);
    }

    // Barra inferior
    g.setColour (line); g.drawRoundedRectangle (18, 946, 1500, 68, 14.f, 2.f);
    g.setColour (purple);
    for (int i = 0; i < 68; ++i)
    {
        const float h = 4.f + 42.f * std::abs (std::sin ((float) i * 1.7f) * std::sin ((float) i * 0.21f));
        g.fillRect (292.f + (float) i * 3.f, 980.f - h / 2, 1.5f, h); g.fillRect (1012.f + (float) i * 3.f, 980.f - h / 2, 1.5f, h);
    }
    g.setColour (text); g.setFont (font (20.f).withExtraKerningFactor (0.25f));
    g.drawText (juce::String::fromUTF8 ("TU VOZ, EN SU MEJOR VERSI\xc3\x93N"), 520, 965, 470, 30, juce::Justification::centred);
}
AdmEditor::AdmEditor (AdmProcessor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (768, 512, W, H);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (1152, 768);
}
AdmEditor::~AdmEditor() { setLookAndFeel (nullptr); }
void AdmEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); }
