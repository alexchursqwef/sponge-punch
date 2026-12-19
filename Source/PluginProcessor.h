#pragma once
#include <JuceHeader.h>
#include <array>

class SpongePunchAudioProcessor final : public juce::AudioProcessor
{
public:
    enum Module { Noise, Tune, Pitch, EQ, ChannelEQ, Comp, Sat, DeEsser, Doubler, Delay, Reverb, Stereo, Limiter, Flanger, Chorus, Phaser, Flangus, ModuleCount };
    SpongePunchAudioProcessor();
    ~SpongePunchAudioProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SPONGE PUNCH"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void setModuleEnabled(int id, bool enabled);
    bool isModuleEnabled(int id) const;
    void setModuleOrder(const juce::Array<int>& order);
    juce::Array<int> getModuleOrder() const;
    void addModule(int id);
    void removeModule(int id);
    void applyArtistPreset(int preset);
    float getInputLevel() const { return inputLevel.load(); }
    float getOutputLevel() const { return outputLevel.load(); }
    float getDetectedPitch() const { return detectedPitch.load(); }
    float getAdaptiveAmount() const { return adaptiveAmount.load(); }
    void setAdaptive(bool b) { adaptive.store(b); }
    bool isAdaptive() const { return adaptive.load(); }
    juce::AudioProcessorValueTreeState parameters;

private:
    std::array<std::atomic<bool>, ModuleCount> enabled;
    juce::Array<int> order;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay { 192000 };
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Phaser<float> phaser;
    juce::dsp::IIR::Filter<float> lowFilter, highFilter;
    juce::dsp::Limiter<float> limiter;
    juce::AudioBuffer<float> scratch;
    std::atomic<float> inputLevel { 0 }, outputLevel { 0 }, detectedPitch { 0 }, adaptiveAmount { 0 };
    std::atomic<bool> adaptive { false };
    double sampleRateHz = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpongePunchAudioProcessor)
};
