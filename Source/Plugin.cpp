#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class Processor : public juce::AudioProcessor {
public:
    Processor() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)) {}

    std::atomic<int> genre{0}, key{9}, minor{1};
    std::atomic<uint32_t> prog{engine::pack(0, true, 0)};

    void generate() {
        const bool m = minor != 0;
        auto next = engine::pack(genre, m, 0);
        if (next == prog) next = engine::pack(genre, m, 1);
        prog = next;
    }

    void prepareToPlay(double sr, int) override { rate = sr; held = {}; level = 0; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals noDenormals;
        audio.clear();
        midi.clear();
        bool playing = false;
        double ppq = 0, bpm = 120;
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition()) {
                playing = pos->getIsPlaying();
                ppq = pos->getPpqPosition().orFallback(0.0);
                bpm = pos->getBpm().orFallback(120.0);
            }
        const uint32_t p = prog;
        const int k = key;
        const bool m = minor != 0;
        int last = -2;
        for (int i = 0; i < audio.getNumSamples(); ++i) {
            const double beat = ppq + i * bpm / (60.0 * rate);
            const int chord = playing && beat >= 0 ? (int) (beat / 4.0) % 4 : -1; // 1 acorde por compás
            if (chord != last) {
                last = chord;
                std::array<int, 4> wanted{};
                if (chord >= 0) wanted = engine::notes(p, chord, k, m);
                if (wanted != held) {
                    for (int n : held)   if (n > 0) midi.addEvent(juce::MidiMessage::noteOff(1, n), i);
                    for (int n : wanted) if (n > 0) midi.addEvent(juce::MidiMessage::noteOn(1, n, 0.8f), i);
                    held = wanted;
                    level = 0;
                }
            }
            if (held[0] == 0) continue;
            level = juce::jmin(1.0f, level + (float) (100.0 / rate)); // entrada suave
            float out = 0;
            for (size_t v = 0; v < 4; ++v) {
                phase[v] = std::fmod(phase[v] + juce::MidiMessage::getMidiNoteInHertz(held[v]) / rate, 1.0);
                out += (float) std::sin(juce::MathConstants<double>::twoPi * phase[v]);
            }
            for (int c = 0; c < audio.getNumChannels(); ++c) audio.setSample(c, i, out * level * 0.08f);
        }
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Urban Chords Pro"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override {
        juce::MemoryOutputStream s(d, false);
        s.writeInt(genre); s.writeInt(key); s.writeInt(minor); s.writeInt((int) prog.load());
    }
    void setStateInformation(const void* d, int size) override {
        if (size < 16) return;
        juce::MemoryInputStream s(d, (size_t) size, false);
        genre = juce::jlimit(0, 6, s.readInt());
        key = juce::jlimit(0, 11, s.readInt());
        minor = juce::jlimit(0, 1, s.readInt());
        prog = (uint32_t) s.readInt();
    }
private:
    std::array<int, 4> held{};
    std::array<double, 4> phase{};
    double rate = 44100;
    float level = 0;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Editor(Processor& owner) : AudioProcessorEditor(owner), p(owner) {
        genre.addItemList({juce::String::fromUTF8("Reguetón"), "Afrobeats", "Dancehall", "Merengue", "Salsa", "Hip Hop", "Rap"}, 1);
        key.addItemList({"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 1);
        scale.addItemList({"Mayor", "Menor"}, 1);
        genre.setSelectedId(p.genre + 1, juce::dontSendNotification);
        key.setSelectedId(p.key + 1, juce::dontSendNotification);
        scale.setSelectedId(p.minor + 1, juce::dontSendNotification);
        genre.onChange = [this] { p.genre = genre.getSelectedId() - 1; p.generate(); };
        key.onChange = [this] { p.key = key.getSelectedId() - 1; };
        scale.onChange = [this] { p.minor = scale.getSelectedId() - 1; p.generate(); };
        button.onClick = [this] { p.generate(); };
        for (auto* c : std::initializer_list<juce::Component*>{&genre, &key, &scale, &button}) addAndMakeVisible(c);
        setSize(600, 300);
        startTimerHz(15);
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff14121f));
        g.setColour(juce::Colour(0xffffb020));
        g.setFont(28.0f);
        g.drawText("URBAN CHORDS PRO", 20, 10, 560, 40, juce::Justification::centredLeft);
        for (int i = 0; i < 4; ++i) {
            juce::Rectangle<int> box(20 + i * 142, 130, 134, 90);
            g.setColour(juce::Colour(0xff2a2640));
            g.fillRoundedRectangle(box.toFloat(), 10.0f);
            g.setColour(juce::Colours::white);
            g.drawText(engine::name(engine::notes(p.prog, i, p.key, p.minor != 0)), box, juce::Justification::centred);
        }
    }
    void resized() override {
        genre.setBounds(20, 70, 220, 32);
        key.setBounds(260, 70, 150, 32);
        scale.setBounds(430, 70, 150, 32);
        button.setBounds(200, 240, 200, 40);
    }
private:
    void timerCallback() override { repaint(); }
    Processor& p;
    juce::ComboBox genre, key, scale;
    juce::TextButton button{"Generate Chords"};
};

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
