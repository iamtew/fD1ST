#include "PluginEditor.h"

fD1STAudioProcessorEditor::fD1STAudioProcessorEditor (fD1STAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), spectrum (p)
{
    setSize (900, 520);
    setResizable (false, false);

    logo = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);

    title.setText ("fD1ST", juce::dontSendNotification);
    title.setFont (fd1st::boldFont (28.f));
    title.setColour (juce::Label::textColourId, fd1st::kSage);
    title.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (title);

    spoken.setText ("DIST", juce::dontSendNotification);
    spoken.setFont (fd1st::boldFont (14.f));
    spoken.setColour (juce::Label::textColourId, fd1st::kSage.withAlpha (0.8f));
    spoken.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (spoken);

    addAndMakeVisible (spectrum);
    spectrum.selectedBand = band;
    spectrum.onBandPicked = [this] (int b) { attachBand (b); };

    const char* names[] { "Lo", "Mid", "Hi" };
    for (int i = 0; i < 3; ++i)
    {
        bandBtn[i].setButtonText (names[i]);
        bandBtn[i].setClickingTogglesState (true);
        bandBtn[i].setRadioGroupId (1);
        bandBtn[i].setColour (juce::TextButton::buttonColourId, fd1st::kForest);
        bandBtn[i].setColour (juce::TextButton::buttonOnColourId, fd1st::kEmerald);
        bandBtn[i].setColour (juce::TextButton::textColourOffId, fd1st::kSage);
        bandBtn[i].setColour (juce::TextButton::textColourOnId, fd1st::kWhite);
        addAndMakeVisible (bandBtn[i]);
        bandBtn[i].onClick = [this, i]
        {
            attachBand (i);
            spectrum.selectedBand = i;
            spectrum.repaint();
        };
    }
    bandBtn[band].setToggleState (true, juce::dontSendNotification);

    styleKnob (drive);
    styleKnob (mix);
    styleKnob (out);
    addAndMakeVisible (drive);
    addAndMakeVisible (mix);
    addAndMakeVisible (out);

    auto lab = [] (juce::Label& l, const char* t)
    {
        l.setText (t, juce::dontSendNotification);
        l.setFont (fd1st::boldFont (12.f));
        l.setColour (juce::Label::textColourId, fd1st::kSage);
        l.setJustificationType (juce::Justification::centred);
    };
    lab (driveLabel, "Drive");
    lab (mixLabel, "Mix");
    lab (outLabel, "Out");
    addAndMakeVisible (driveLabel);
    addAndMakeVisible (mixLabel);
    addAndMakeVisible (outLabel);

    outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.apvts, ParamID::out_db, out);
    attachBand (band);
}

void fD1STAudioProcessorEditor::styleKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    s.setColour (juce::Slider::rotarySliderFillColourId, fd1st::kEmerald);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, fd1st::kForest);
    s.setColour (juce::Slider::thumbColourId, fd1st::kWhite);
    s.setColour (juce::Slider::textBoxTextColourId, fd1st::kWhite);
    s.setColour (juce::Slider::textBoxOutlineColourId, fd1st::kForest);
}

void fD1STAudioProcessorEditor::attachBand (int b)
{
    band = juce::jlimit (0, 2, b);
    driveAtt.reset();
    mixAtt.reset();
    driveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.apvts, ParamID::kDriveIds[band], drive);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.apvts, ParamID::kMixIds[band], mix);
    for (int i = 0; i < 3; ++i)
        bandBtn[i].setToggleState (i == band, juce::dontSendNotification);
}

void fD1STAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (fd1st::kMain);
    if (logo.isValid())
        g.drawImageWithin (logo, 24, 16, 56, 56, juce::RectanglePlacement::centred);
}

void fD1STAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    auto head = r.removeFromTop (56);
    head.removeFromLeft (64);
    title.setBounds (head.removeFromTop (32));
    spoken.setBounds (head.removeFromTop (20));
    r.removeFromTop (8);

    auto strip = r.removeFromBottom (140);
    r.removeFromBottom (8);
    spectrum.setBounds (r);

    auto btns = strip.removeFromLeft (90);
    for (int i = 0; i < 3; ++i)
        bandBtn[i].setBounds (btns.removeFromTop (36).reduced (4, 4));

    auto knob = [&] (juce::Slider& s, juce::Label& l)
    {
        auto k = strip.removeFromLeft (120);
        s.setBounds (k.removeFromTop (110));
        l.setBounds (k);
    };
    knob (drive, driveLabel);
    knob (mix, mixLabel);
    strip.removeFromLeft (16);
    knob (out, outLabel);
}
