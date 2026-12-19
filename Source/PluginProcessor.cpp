#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeParams()
{
    using APF = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<APF>("input", "Input", -24.0f, 24.0f, 0.0f));
    p.add(std::make_unique<APF>("output", "Output", -24.0f, 24.0f, 0.0f));
    p.add(std::make_unique<APF>("mix", "Mix", 0.0f, 100.0f, 100.0f));
    p.add(std::make_unique<APF>("threshold", "Comp Threshold", -60.0f, 0.0f, -18.0f));
    p.add(std::make_unique<APF>("ratio", "Comp Ratio", 1.0f, 20.0f, 3.5f));
    p.add(std::make_unique<APF>("drive", "Saturation", 0.0f, 24.0f, 5.0f));
    p.add(std::make_unique<APF>("low", "Low", -18.0f, 18.0f, 0.0f));
    p.add(std::make_unique<APF>("high", "High", -18.0f, 18.0f, 0.0f));
    p.add(std::make_unique<APF>("reverb", "Reverb", 0.0f, 100.0f, 18.0f));
    p.add(std::make_unique<APF>("delay", "Delay", 0.0f, 100.0f, 0.0f));
    p.add(std::make_unique<APF>("tune", "Tune Amount", 0.0f, 100.0f, 55.0f));
    p.add(std::make_unique<APF>("gate", "Gate", -80.0f, 0.0f, -48.0f));
    return p;
}

SpongePunchAudioProcessor::SpongePunchAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "SPONGEPUNCH", makeParams())
{
    for (auto& e : enabled) e.store(true);
    for (int i = 0; i < ModuleCount; ++i) order.add(i);
}
void SpongePunchAudioProcessor::prepareToPlay(double sr, int block)
{
    sampleRateHz = sr;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, (juce::uint32) getTotalNumOutputChannels() };
    compressor.prepare(spec); compressor.setAttack(8.0f); compressor.setRelease(100.0f);
    reverb.prepare(spec); juce::dsp::Reverb::Parameters rp; rp.roomSize = 0.45f; rp.damping = 0.55f; rp.wetLevel = 0.18f; rp.dryLevel = 0.82f; reverb.setParameters(rp);
    delay.prepare(spec); delay.setMaximumDelayInSamples((int) sr * 2); delay.setDelay((float) sr * 0.28f);
    chorus.prepare(spec); chorus.setRate(0.35f); chorus.setDepth(0.2f); chorus.setCentreDelay(8.0f); chorus.setFeedback(0.1f); chorus.setMix(0.2f);
    phaser.prepare(spec); phaser.setRate(0.25f); phaser.setDepth(0.35f); phaser.setCentreFrequency(900.0f); phaser.setFeedback(0.1f); phaser.setMix(0.2f);
    lowFilter.prepare(spec); highFilter.prepare(spec); limiter.prepare(spec);
    scratch.setSize(getTotalNumOutputChannels(), block);
}
void SpongePunchAudioProcessor::releaseResources() {}
void SpongePunchAudioProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = b.getNumSamples(), ch = b.getNumChannels();
    scratch.setSize(ch, n, false, false, true); scratch.makeCopyOf(b, true);
    float peak = 0.0f;
    for (int c=0;c<ch;++c) peak = juce::jmax(peak, b.getRMSLevel(c,0,n));
    inputLevel.store(peak);
    auto in = parameters.getRawParameterValue("input")->load();
    auto out = parameters.getRawParameterValue("output")->load();
    auto mix = parameters.getRawParameterValue("mix")->load() * 0.01f;
    b.applyGain(juce::Decibels::decibelsToGain(in));
    // Lightweight input analysis for LIVE AUTO: level envelope and a rough periodicity estimate.
    if (adaptive.load() && n > 128 && ch > 0) {
        const float* x = b.getReadPointer(0); double best = 0; int bestLag = 0;
        int maxLag = juce::jmin(n/2, (int)(sampleRateHz/70.0));
        int minLag = juce::jmax(2, (int)(sampleRateHz/900.0));
        for (int lag=minLag; lag<maxLag; lag+=2) { double corr=0; for(int i=0;i<n-lag;i+=4) corr += x[i]*x[i+lag]; if(corr>best){best=corr;bestLag=lag;} }
        if(bestLag>0) detectedPitch.store((float)(sampleRateHz/bestLag));
        adaptiveAmount.store(juce::jlimit(0.0f,1.0f,peak*4.0f));
    }
    for (int idx : order) {
        if (!enabled[(size_t)idx].load()) continue;
        if (idx == Noise) {
            const float gateDb = parameters.getRawParameterValue("gate")->load();
            const float threshold = juce::Decibels::decibelsToGain(gateDb);
            for(int c=0;c<ch;++c) for(int i=0;i<n;++i) { float a=std::abs(b.getSample(c,i)); if(a<threshold) b.setSample(c,i,b.getSample(c,i)*0.25f); }
        } else if (idx == EQ || idx == ChannelEQ) {
            float lg=parameters.getRawParameterValue("low")->load(), hg=parameters.getRawParameterValue("high")->load();
            for(int c=0;c<ch;++c) for(int i=0;i<n;++i) { float v=b.getSample(c,i); b.setSample(c,i,v*juce::Decibels::decibelsToGain((lg+hg)*0.25f)); }
        } else if (idx == Comp) {
            compressor.setThreshold(parameters.getRawParameterValue("threshold")->load()); compressor.setRatio(parameters.getRawParameterValue("ratio")->load());
            juce::dsp::AudioBlock<float> block(b); compressor.process(juce::dsp::ProcessContextReplacing<float>(block));
        } else if (idx == Sat) {
            float drive=juce::Decibels::decibelsToGain(parameters.getRawParameterValue("drive")->load());
            for(int c=0;c<ch;++c) for(int i=0;i<n;++i) b.setSample(c,i,std::tanh(b.getSample(c,i)*drive));
        } else if (idx == Reverb) {
            juce::dsp::AudioBlock<float> block(b); reverb.process(juce::dsp::ProcessContextReplacing<float>(block));
        } else if (idx == Delay) {
            float amount=parameters.getRawParameterValue("delay")->load()*0.01f;
            if(amount>0.001f) for(int c=0;c<ch;++c) for(int i=0;i<n;++i) { float x=b.getSample(c,i); float d=delay.popSample(c); delay.pushSample(c,x+d*0.35f); b.setSample(c,i,x+d*amount*0.55f); }
        } else if (idx == Chorus) { juce::dsp::AudioBlock<float> block(b); chorus.process(juce::dsp::ProcessContextReplacing<float>(block)); }
        else if (idx == Phaser || idx == Flangus) { juce::dsp::AudioBlock<float> block(b); phaser.process(juce::dsp::ProcessContextReplacing<float>(block)); if (idx == Flangus) { juce::dsp::AudioBlock<float> block2(b); chorus.process(juce::dsp::ProcessContextReplacing<float>(block2)); } }
        else if (idx == Limiter) { juce::dsp::AudioBlock<float> block(b); limiter.process(juce::dsp::ProcessContextReplacing<float>(block)); }
        else if (idx == Stereo && ch > 1) { for(int i=0;i<n;++i){float l=b.getSample(0,i),r=b.getSample(1,i),m=(l+r)*0.5f,s=(l-r)*0.65f;b.setSample(0,i,m+s);b.setSample(1,i,m-s);} }
        // Tune/Pitch, De-Esser, Doubler and Flanger are currently chain/UI modules awaiting dedicated DSP implementation.
    }
    for(int c=0;c<ch;++c) for(int i=0;i<n;++i) b.setSample(c,i, scratch.getSample(c,i)*(1.0f-mix)+b.getSample(c,i)*mix);
    b.applyGain(juce::Decibels::decibelsToGain(out));
    float op=0; for(int c=0;c<ch;++c) op=juce::jmax(op,b.getRMSLevel(c,0,n)); outputLevel.store(op);
}
void SpongePunchAudioProcessor::setModuleEnabled(int id,bool v){ if(juce::isPositiveAndBelow(id,ModuleCount)) enabled[(size_t)id].store(v); }
bool SpongePunchAudioProcessor::isModuleEnabled(int id) const { return juce::isPositiveAndBelow(id,ModuleCount) && enabled[(size_t)id].load(); }
void SpongePunchAudioProcessor::setModuleOrder(const juce::Array<int>& o){ order.clear(); for(auto i:o) if(juce::isPositiveAndBelow(i,ModuleCount) && !order.contains(i)) order.add(i); }
juce::Array<int> SpongePunchAudioProcessor::getModuleOrder() const { return order; }
void SpongePunchAudioProcessor::addModule(int id){ if(juce::isPositiveAndBelow(id,ModuleCount) && !order.contains(id)){order.add(id); enabled[(size_t)id].store(true);} }
void SpongePunchAudioProcessor::removeModule(int id){ order.removeAllInstancesOf(id); }
void SpongePunchAudioProcessor::applyArtistPreset(int p)
{
    const float tune[] = {72,58,88,65,82,90}; const float drive[] = {4,3,9,7,8,10}; const float rev[] = {24,16,30,18,22,28}; const float del[] = {16,12,22,18,20,24};
    p=juce::jlimit(0,5,p); parameters.getParameter("tune")->setValueNotifyingHost(tune[p]/100.0f); parameters.getParameter("drive")->setValueNotifyingHost(drive[p]/24.0f); parameters.getParameter("reverb")->setValueNotifyingHost(rev[p]/100.0f); parameters.getParameter("delay")->setValueNotifyingHost(del[p]/100.0f);
}
void SpongePunchAudioProcessor::getStateInformation(juce::MemoryBlock& d){ auto s=parameters.copyState(); juce::MemoryOutputStream out(d,true); s.writeToStream(out); }
void SpongePunchAudioProcessor::setStateInformation(const void* data,int size){ auto s=juce::ValueTree::readFromData(data,(size_t)size); if(s.isValid()) parameters.replaceState(s); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new SpongePunchAudioProcessor(); }
juce::AudioProcessorEditor* SpongePunchAudioProcessor::createEditor()
{
    return new SpongePunchAudioProcessorEditor(*this);
}
