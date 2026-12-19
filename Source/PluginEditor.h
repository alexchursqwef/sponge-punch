#pragma once
#include "PluginProcessor.h"

class SpongePunchAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SpongePunchAudioProcessorEditor(SpongePunchAudioProcessor&);
    ~SpongePunchAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class Pedal final : public juce::Component
    {
    public:
        Pedal(SpongePunchAudioProcessorEditor& o, int m) : owner(o), module(m) {}
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        int module; SpongePunchAudioProcessorEditor& owner;
    };
    void timerCallback() override;
    void rebuildPedals();
    void showModuleMenu();
    void setArtist(int);
    SpongePunchAudioProcessor& processor;
    juce::OwnedArray<Pedal> pedals;
    juce::ComboBox artistBox;
    juce::TextButton liveAuto { "LIVE AUTO: OFF" }, recordButton { "ANALYZE INPUT" }, addButton { "+ ADD" }, deleteButton { "REMOVE" }, bypassButton { "BYPASS ALL" };
    juce::Slider input, output, mix, tune, drive, reverb, delay;
    juce::Label title, hint, status, presetLabel;
    juce::Rectangle<int> chainArea, libraryArea;
    int dragged = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpongePunchAudioProcessorEditor)
};
