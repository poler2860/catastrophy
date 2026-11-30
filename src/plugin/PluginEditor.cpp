#include "plugin/PluginEditor.h"

namespace cp
{

namespace
{
    const juce::Colour kBackground { 0xff1b1d22 };
    const juce::Colour kText       { 0xffe8e6e3 };
    const juce::Colour kDim        { 0xff8a8f98 };
    const juce::Colour kFault      { 0xffe0453a };

    constexpr int kStripWidth = 190;
    constexpr int kTopBar     = 96;

    void setUpKnob (juce::Slider& knob, juce::Label& label, const juce::String& text)
    {
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
    }
}

// --- SlotStrip ---------------------------------------------------------------------

class SlotStrip final : public juce::Component
{
public:
    SlotStrip (PluginProcessor& p, int slotId, int position, int count)
        : processor (p), slot (slotId)
    {
        const auto typeId = p.getBoard().typeOf (slot);
        desc = p.getRegistry().find (typeId);

        title.setText ((desc != nullptr ? desc->name : "Missing: " + typeId) + "  (S" + juce::String (slot + 1) + ")",
                       juce::dontSendNotification);
        title.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        title.setColour (juce::Label::textColourId, juce::Colours::black);
        addAndMakeVisible (title);

        moveLeft.setEnabled (position > 0);
        moveRight.setEnabled (position < count - 1);
        moveLeft.onClick  = [this, position] { processor.movePedal (slot, position - 1); };
        moveRight.onClick = [this, position] { processor.movePedal (slot, position + 1); };
        remove.onClick    = [this] { processor.removePedal (slot); };
        for (auto* b : { &moveLeft, &moveRight, &remove })
            addAndMakeVisible (b);

        if (desc == nullptr)
            return;

        auto& pool = p.getPool();
        bypassAttachment = std::make_unique<juce::ButtonParameterAttachment> (pool.bypassParameter (slot), bypass);
        addAndMakeVisible (bypass);

        addRow ("Mix", pool.mixParameter (slot));
        for (int i = 0; i < static_cast<int> (desc->params.size()); ++i)
            addRow (desc->params[idx (i)].name, pool.parameter (slot, i));
    }

    int getSlot() const noexcept { return slot; }

    void setFaulted (bool f)
    {
        if (f != faulted) { faulted = f; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        const auto colour = desc != nullptr ? juce::Colour (desc->colour) : juce::Colours::grey;
        g.setColour (colour);
        g.fillRoundedRectangle (getLocalBounds().reduced (4).toFloat(), 8.0f);

        if (faulted)
        {
            g.setColour (kFault);
            g.drawRoundedRectangle (getLocalBounds().reduced (4).toFloat(), 8.0f, 3.0f);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (10);
        title.setBounds (area.removeFromTop (22));

        auto buttons = area.removeFromBottom (24);
        const int w = buttons.getWidth() / 3;
        moveLeft.setBounds (buttons.removeFromLeft (w).reduced (2, 0));
        remove.setBounds (buttons.removeFromLeft (w).reduced (2, 0));
        moveRight.setBounds (buttons.reduced (2, 0));

        if (desc == nullptr)
            return;

        bypass.setBounds (area.removeFromTop (24));
        const int rowHeight = std::min (40, area.getHeight() / std::max (1, static_cast<int> (sliders.size())));
        for (size_t i = 0; i < sliders.size(); ++i)
        {
            auto row = area.removeFromTop (rowHeight);
            labels[i]->setBounds (row.removeFromTop (14));
            sliders[i]->setBounds (row);
        }
    }

private:
    void addRow (const juce::String& name, juce::RangedAudioParameter& param)
    {
        auto label = std::make_unique<juce::Label> (juce::String(), name);
        label->setFont (juce::FontOptions (12.0f));
        label->setColour (juce::Label::textColourId, juce::Colours::black);
        addAndMakeVisible (*label);

        auto slider = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
        slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 72, 18);
        slider->setColour (juce::Slider::textBoxTextColourId, juce::Colours::black);
        addAndMakeVisible (*slider);

        attachments.push_back (std::make_unique<juce::SliderParameterAttachment> (param, *slider));
        labels.push_back (std::move (label));
        sliders.push_back (std::move (slider));
    }

    PluginProcessor&       processor;
    const int              slot;
    const PedalDescriptor* desc = nullptr;
    bool                   faulted = false;

    juce::Label        title;
    juce::ToggleButton bypass { "Bypass" };
    juce::TextButton   moveLeft { "<" }, moveRight { ">" }, remove { "X" };
    std::vector<std::unique_ptr<juce::Label>>  labels;
    std::vector<std::unique_ptr<juce::Slider>> sliders;

    // Declared last: destroyed before the controls they attach to.
    std::unique_ptr<juce::ButtonParameterAttachment>        bypassAttachment;
    std::vector<std::unique_ptr<juce::SliderParameterAttachment>> attachments;
};

// --- PluginEditor ------------------------------------------------------------------

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      inGainAttachment  (p.getState(), "in_gain",  inGainKnob),
      outGainAttachment (p.getState(), "out_gain", outGainKnob)
{
    setUpKnob (inGainKnob,  inGainLabel,  "Input");
    setUpKnob (outGainKnob, outGainLabel, "Output");
    for (auto* c : std::initializer_list<juce::Component*> { &inGainKnob, &outGainKnob, &inGainLabel, &outGainLabel })
        addAndMakeVisible (c);

    addMenu.setTextWhenNothingSelected ("Add pedal...");
    addMenu.onChange = [this]
    {
        const int index = addMenu.getSelectedItemIndex();
        const auto types = processor.getRegistry().list();
        addMenu.setSelectedId (0, juce::dontSendNotification);
        if (index >= 0 && index < static_cast<int> (types.size()))
            processor.addPedal (types[idx (index)].typeId);
    };
    refreshAddMenu();
    addAndMakeVisible (addMenu);

    viewport.setViewedComponent (&stripHolder, false);
    viewport.setScrollBarsShown (false, true);
    addAndMakeVisible (viewport);

    processor.getBoard().addListener (this);
    rebuildStrips();
    startTimerHz (10);

    setResizable (true, true);
    setResizeLimits (640, 360, 1920, 1080);
    getConstrainer()->setFixedAspectRatio (16.0 / 9.0);
    setSize (960, 540);
}

PluginEditor::~PluginEditor()
{
    processor.getBoard().removeListener (this);
}

void PluginEditor::refreshAddMenu()
{
    addMenu.clear (juce::dontSendNotification);
    int id = 1;
    for (const auto& d : processor.getRegistry().list())
        addMenu.addItem (d.category + " / " + d.name, id++);
}

void PluginEditor::rebuildStrips()
{
    strips.clear();

    const auto order = processor.getBoard().order();
    for (size_t i = 0; i < order.size(); ++i)
    {
        auto strip = std::make_unique<SlotStrip> (processor, order[i], static_cast<int> (i), static_cast<int> (order.size()));
        stripHolder.addAndMakeVisible (*strip);
        strips.push_back (std::move (strip));
    }

    resized();
}

void PluginEditor::timerCallback()
{
    for (auto& strip : strips)
        if (processor.getEngine().takeFault (strip->getSlot()))
            strip->setFaulted (true);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBackground);

    g.setColour (kText);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("Catastrophy Pedals", 16, 0, 400, kTopBar / 2, juce::Justification::centredLeft);

    g.setColour (kDim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("v" CP_VERSION_STRING " - M1 dev UI  |  latency " + juce::String (processor.getLatencySamples()) + " smp",
                16, kTopBar / 2, 400, 20, juce::Justification::centredLeft);
}

void PluginEditor::resized()
{
    auto area = getLocalBounds();
    auto top  = area.removeFromTop (kTopBar).reduced (12, 8);

    auto knobs = top.removeFromRight (180);
    for (auto [knob, label] : { std::pair { &inGainKnob, &inGainLabel }, std::pair { &outGainKnob, &outGainLabel } })
    {
        auto col = knobs.removeFromLeft (90);
        label->setBounds (col.removeFromTop (16));
        knob->setBounds (col);
    }

    addMenu.setBounds (top.removeFromRight (220).withSizeKeepingCentre (220, 28));

    viewport.setBounds (area.reduced (8));
    const int h = viewport.getHeight() - viewport.getScrollBarThickness();
    stripHolder.setSize (std::max (viewport.getWidth(), static_cast<int> (strips.size()) * kStripWidth), h);

    int x = 0;
    for (auto& strip : strips)
    {
        strip->setBounds (x, 0, kStripWidth, h);
        x += kStripWidth;
    }

    repaint();
}

juce::AudioProcessorEditor* createPluginEditor (PluginProcessor& p)
{
    return new PluginEditor (p);
}

} // namespace cp
