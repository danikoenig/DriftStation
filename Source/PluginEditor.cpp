#include "PluginEditor.h"
#include "Colours.h"

using namespace DriftColours;

namespace
{
    constexpr int W = DriftPanel::baseW, H = DriftPanel::baseH;
    constexpr int margin = 14, gap = 12, headerH = 44, mainH = 300;
}

DriftPanel::DriftPanel (DriftStationProcessor& p)
    : processor (p),
      algoSelector (p.apvts), memoryView (p),
      hpfSwitch (*p.apvts.getParameter (ParamIDs::hpf), { "OFF", "40", "120", "300" }, accent),
      lpfSwitch (*p.apvts.getParameter (ParamIDs::lpf), { "OFF", "1.5k", "4k", "9k" }, accent),
      recSwitch (*p.apvts.getParameter (ParamIDs::record), { "OFF", "GRP 1", "GRP 2", "ALL" }, rec),
      gateSwitch (*p.apvts.getParameter (ParamIDs::gate), { "OFF", "NORMAL", "SENS" }, textDim.brighter (0.4f)),
      tempoFader (p.apvts),
      tempoRangeSwitch (*p.apvts.getParameter (ParamIDs::tempoRange), { "8", "16", "TAPE" }, warn, false),
      eraseButton (*p.apvts.getParameter (ParamIDs::erase), "ERASE", warn)
{
    DriftColours::activate ((int) p.apvts.getRawParameterValue (ParamIDs::theme)->load());
    lnf.applyTheme();
    setLookAndFeel (&lnf);

    addAndMakeVisible (algoSelector);
    addAndMakeVisible (memoryView);
    addAndMakeVisible (inBar);
    addAndMakeVisible (loopBar);

    auto& s = p.apvts;
    kIn.setup (*this, s, ParamIDs::inGain, "In  Auto", text);
    kIn.slider.getProperties().set ("bipolar", true);
    kBlur.setup (*this, s, ParamIDs::blur, "Blur", accent);
    kDrift.setup (*this, s, ParamIDs::drift, "Drift", accent);
    kTranspose.setup (*this, s, ParamIDs::transpose, "Transpose", warn);
    kTranspose.slider.getProperties().set ("bipolar", true);
    kSupcom.setup (*this, s, ParamIDs::supcom, "Sup | Com", accent2);
    kSupcom.slider.getProperties().set ("bipolar", true);
    kFb.setup (*this, s, ParamIDs::fb, "Feedback", accent);
    kFb.slider.getProperties().set ("mark", 1.0 / 1.25);
    kMix.setup (*this, s, ParamIDs::mix, "Mix", accent);
    kMix.label.setColour (juce::Label::textColourId, text);
    kLimit.setup (*this, s, ParamIDs::limit, "Limiter", text);
    kLimit.slider.getProperties().set ("grLight", 0.0);

    kIn.slider.setTooltip ("Auto gain: the input is always brought to a good working level, loud signals are pulled down, "
                           "quiet ones lifted. The knob trims the target by +/-12 dB. Centre = 0.");
    kBlur.slider.setTooltip ("Delays: cross-feedback between the delay lines, the content slowly blurs. "
                             "Granular: noise modulation of the grain position. No effect in Giant Reverb.");
    kDrift.slider.setTooltip ("Delays: asynchronous LFO, modulated by a slow chaotic signal, moves the delays in the stereo field. "
                              "Granular: the same LFO moves the grain positions. No effect in Giant Reverb.");
    kTranspose.slider.setTooltip ("Transposes the memory output in semitones. Centre = 0, left down to -24, right up to +12.");
    kSupcom.slider.setTooltip ("Centre: off. Left: Suppressor, loud new sounds push out the recorded ones. "
                               "Right: Compressor, evens out the level of the memory content.");
    kFb.slider.setTooltip ("Feedback. Below 1.0 the sounds fade out, at 1.0 they stay, above 1.0 they grow "
                           "(the tape-style limiter keeps them from clipping). White tick = 1.0.");
    kMix.slider.setTooltip ("Balance between input and memory. Centre = equal.");
    kLimit.slider.setTooltip ("Output limiter with auto gain, ceiling -1 dBFS. Fully open (right) = only catches peaks. "
                             "Turn it back to lower the threshold: the limiter works harder and the output gets denser. "
                             "The ring lights up red with the gain reduction.");

    addAndMakeVisible (tempoFader);
    addAndMakeVisible (tempoRangeSwitch);
    tempoFader.setTooltip ("Varispeed like the pitch fader of an SL-1200: the memory plays slower (up) or faster (down) and the pitch follows, "
                           "like tape. Centre = original speed (green light). Double-click resets. Delays only.\n"
                           "Trick: slow down, record, go back to 0: what you recorded now sounds higher and faster.");
    tempoRangeSwitch.setTooltip ("Fader range: 8 % or 16 % like a turntable, TAPE = from one octave down (-50 %) to one octave up (+100 %).");

    for (auto* sw : { &hpfSwitch, &lpfSwitch, &recSwitch, &gateSwitch })
        addAndMakeVisible (*sw);
    hpfSwitch.setTooltip ("High-pass filter in the loop (Hz). Higher = thinner with every repeat.");
    lpfSwitch.setTooltip ("Low-pass filter in the loop. 1.5k = darkest, 9k = subtle.");
    recSwitch.setTooltip ("OFF: play the memory, input is only mixed in (good for soloing). "
                          "GRP 1 / GRP 2: record into one group of delay lines (L / R input). ALL: record into all lines.");
    gateSwitch.setTooltip ("Noise gate on the input, keeps long recordings clean. SENS = 20 dB lower threshold.");

    setupToggle (reverseButton, "REVERSE", accent2, ParamIDs::reverse, reverseAtt, "Play the memory backwards.");
    setupToggle (monoButton, "MONO IN", textDim.brighter (0.4f), ParamIDs::monoIn, monoAtt,
                 "Sum the left and right input and send it to both groups.");

    addAndMakeVisible (eraseButton);
    eraseButton.setTooltip ("Hold to fade out the memory.");
    addAndMakeVisible (clearButton);
    clearButton.setTooltip ("Clear the whole memory instantly.");
    clearButton.onClick = [this] { processor.clearMemory(); };

    addAndMakeVisible (menuButton);
    menuButton.setTooltip ("Settings: theme");
    menuButton.onClick = [this] { showMenu(); };
    applyTheme ((int) p.apvts.getRawParameterValue (ParamIDs::theme)->load());

    setSize (W, H);
    startTimerHz (20);
}

DriftPanel::~DriftPanel()
{
    setLookAndFeel (nullptr);
}

void DriftPanel::setupToggle (juce::ToggleButton& b, const juce::String& t, juce::Colour c,
                                      const juce::String& paramID,
                                      std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att,
                                      const juce::String& tip)
{
    b.setButtonText (t);
    b.getProperties().set ("style", "labelled");
    b.getProperties().set ("accent", c.toString());
    b.setTooltip (tip);
    addAndMakeVisible (b);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, paramID, b);
}

void DriftPanel::timerCallback()
{
    const int wantTheme = juce::roundToInt (processor.apvts.getRawParameterValue (ParamIDs::theme)->load());
    if (wantTheme != themeIdx) applyTheme (wantTheme);

    inBar.set (processor.inLevel.load(), processor.inClip.load());
    loopBar.set (processor.engine.loopLevel.load(), processor.engine.limiting.load());

    const int algo = (int) processor.apvts.getRawParameterValue (ParamIDs::algo)->load();
    const bool reverb = algo == drift::giantReverb;
    const bool delays = algo == drift::twoDelays || algo == drift::fourDelays;
    for (auto* k : { &kBlur, &kDrift })
    {
        k->slider.setAlpha (reverb ? 0.35f : 1.0f);
        k->label.setAlpha (reverb ? 0.35f : 1.0f);
    }
    tempoFader.setDimmed (! delays);

    // Limiter-Licht: 0..12 dB Gain Reduction -> 0..1
    const float gr = juce::jlimit (0.0f, 1.0f, processor.limiterGr.load() / 12.0f);
    const float old = (float) kLimit.slider.getProperties()["grLight"];
    if (std::abs (gr - old) > 0.005f)
    {
        kLimit.slider.getProperties().set ("grLight", gr);
        kLimit.slider.repaint();
    }
}

void DriftPanel::paint (juce::Graphics& g)
{
    DriftColours::activate (themeIdx);
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f, bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // Logo: Umlaufbahn mit driftendem Punkt, Titel, by Dani Koenig
    auto header = juce::Rectangle<int> (margin, margin, getWidth() - 2 * margin, headerH);
    {
        const float cx = (float) header.getX() + 11.0f, cy = (float) header.getCentreY();
        g.setColour (accent.withAlpha (0.35f));
        g.drawEllipse (cx - 10.0f, cy - 10.0f, 20.0f, 20.0f, 1.6f);
        g.setColour (accent);
        g.fillEllipse (cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
        g.fillEllipse (cx + 5.0f, cy - 10.5f, 5.0f, 5.0f);
    }
    g.setColour (text);
    g.setFont (DriftColours::fontOpts (19.0f, juce::Font::bold));
    g.drawText ("DRIFT STATION", header.getX() + 34, header.getY() + 4, 220, 22, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (DriftColours::fontOpts (11.0f));
    g.drawText (juce::String::fromUTF8 ("by Dani Koenig  \xc2\xb7  v") + JucePlugin_VersionString,
                header.getX() + 34, header.getY() + 24, 220, 14, juce::Justification::centredLeft);

    // Karten
    for (auto r : { knobCard, bottomCard, tempoCard })
    {
        g.setColour (card);
        g.fillRoundedRectangle (r.toFloat(), 10.0f);
        g.setColour (cardBorder);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 10.0f, 1.0f);
    }

    g.setColour (textDim);
    g.setFont (DriftColours::fontOpts (10.5f, juce::Font::bold));
    g.drawText ("HPF", hpfLabel, juce::Justification::centredLeft);
    g.drawText ("LPF", lpfLabel, juce::Justification::centredLeft);
    g.drawText ("RECORD", recLabel, juce::Justification::centredLeft);
    g.drawText ("GATE", gateLabel, juce::Justification::centredLeft);
}

void DriftPanel::resized()
{
    auto area = getLocalBounds().reduced (margin);
    auto header = area.removeFromTop (headerH);
    menuButton.setBounds (header.removeFromRight (30).withSizeKeepingCentre (30, 26));
    header.removeFromRight (14);
    auto meters = header.removeFromRight (300);
    inBar.setBounds (meters.removeFromLeft (145).withSizeKeepingCentre (145, 18));
    meters.removeFromLeft (10);
    loopBar.setBounds (meters.withSizeKeepingCentre (meters.getWidth(), 18));

    area.removeFromTop (gap);
    auto main = area.removeFromTop (mainH);
    algoSelector.setBounds (main.removeFromLeft (250));
    main.removeFromLeft (gap);
    memoryView.setBounds (main.removeFromLeft (mainH));
    main.removeFromLeft (4);                 // Fader direkt neben der Scheibe, wie am Plattenspieler
    tempoCard = main.removeFromLeft (84);
    main.removeFromLeft (gap);
    knobCard = main;
    {
        auto tc = tempoCard.reduced (6, 10);
        tempoRangeSwitch.setBounds (tc.removeFromBottom (28));
        tc.removeFromBottom (6);
        tempoFader.setBounds (tc);
    }

    auto kc = knobCard.reduced (10, 12);
    const int rowH = kc.getHeight() / 2;
    Knob::layoutRow (kc.removeFromTop (rowH).reduced (0, 4), { &kIn, &kBlur, &kDrift, &kTranspose });
    Knob::layoutRow (kc.reduced (0, 4), { &kSupcom, &kFb, &kLimit, &kMix });

    area.removeFromTop (gap);
    bottomCard = area;
    auto bc = bottomCard.reduced (16, 14);

    // Reihe 1: HPF | LPF | RECORD
    auto row1 = bc.removeFromTop (34);
    const int colW = (row1.getWidth() - 2 * 24) / 3;
    auto place = [] (juce::Rectangle<int> r, juce::Rectangle<int>& label, juce::Component& c, int labelW)
    {
        label = r.removeFromLeft (labelW);
        c.setBounds (r);
    };
    place (row1.removeFromLeft (colW), hpfLabel, hpfSwitch, 40);
    row1.removeFromLeft (24);
    place (row1.removeFromLeft (colW), lpfLabel, lpfSwitch, 40);
    row1.removeFromLeft (24);
    place (row1, recLabel, recSwitch, 60);

    bc.removeFromTop (16);
    auto row2 = bc.removeFromTop (36);
    const int bw = 116;
    reverseButton.setBounds (row2.removeFromLeft (bw));
    row2.removeFromLeft (10);
    eraseButton.setBounds (row2.removeFromLeft (bw));
    row2.removeFromLeft (10);
    clearButton.setBounds (row2.removeFromLeft (bw));

    auto right = row2;
    monoButton.setBounds (right.removeFromRight (104));
    right.removeFromRight (12);
    auto g = right.removeFromRight (222);
    gateLabel = g.removeFromLeft (40);
    gateSwitch.setBounds (g);

    bc.removeFromTop (10);
}

//==============================================================================
DriftStationEditor::DriftStationEditor (DriftStationProcessor& p)
    : AudioProcessorEditor (&p), proc (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits ((int) (W * 0.7), (int) (H * 0.7), W * 2, H * 2);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setSize (W, H);   // oeffnet immer in 100 % (wie One Shooter, Quad Shooter, Repetitor)
}

void DriftStationEditor::paint (juce::Graphics& g)
{
    // Vor allen Kindern: das Theme dieser Instanz aktivieren (mehrere Fenster koennen verschiedene Themes haben)
    DriftColours::activate (juce::roundToInt (proc.apvts.getRawParameterValue (ParamIDs::theme)->load()));
    g.fillAll (bgBottom);
}

void DriftStationEditor::resized()
{
    frameOverlay.attach (*this, (float) W);
    const float s = (float) getWidth() / (float) W;
    panel.setBounds (0, 0, W, H);
    panel.setTransform (juce::AffineTransform::scale (s));
    proc.uiScale.store (s);
}

//==============================================================================
// Theme
void DriftPanel::applyTheme (int index)
{
    themeIdx = juce::jlimit (0, 3, index);
    DriftColours::activate (themeIdx);
    lnf.applyTheme();
    refreshColours();
    sendLookAndFeelChange();
    if (auto* top = getParentComponent()) top->repaint();
    repaint();
}

// Farben, die beim Aufbau fest an Bauteile vergeben werden, aus dem aktiven Theme neu setzen
void DriftPanel::refreshColours()
{
    auto knob = [] (Knob& k, juce::Colour c)
    {
        k.slider.getProperties().set ("accent", c.toString());
        k.label.setColour (juce::Label::textColourId, textDim);
        k.label.setFont (DriftColours::fontOpts (10.5f, juce::Font::bold));
        k.slider.repaint();
    };
    knob (kIn, text);       knob (kBlur, accent);  knob (kDrift, accent);  knob (kTranspose, warn);
    knob (kSupcom, accent2); knob (kFb, accent);   knob (kLimit, text);    knob (kMix, accent);
    kMix.label.setColour (juce::Label::textColourId, text);

    hpfSwitch.setAccent (accent);
    lpfSwitch.setAccent (accent);
    recSwitch.setAccent (rec);
    gateSwitch.setAccent (textDim.brighter (0.4f));
    tempoRangeSwitch.setAccent (warn);
    eraseButton.setAccent (warn);
    clearButton.setAccent (clip);
    reverseButton.getProperties().set ("accent", accent2.toString());
    monoButton.getProperties().set ("accent", textDim.brighter (0.4f).toString());
}

void DriftPanel::showMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addSectionHeader ("THEME");
    const auto names = DriftColours::themeNames();
    for (int i = 0; i < names.size(); ++i)
        m.addItem (i + 1, names[i], true, i == themeIdx);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menuButton).withMinimumWidth (170),
                     [safe = juce::Component::SafePointer<DriftPanel> (this)] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        if (auto* prm = safe->processor.apvts.getParameter (ParamIDs::theme))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (r - 1)));
            prm->endChangeGesture();
        }
        safe->applyTheme (r - 1);
    });
}
