#include "Reverb.h"
#include <algorithm>

Reverb::Reverb() {
  combFilters.resize(4);  // Initialize 4 comb filters
  allPassFilters.resize(2);
}

Reverb::~Reverb() {}

void Reverb::setSampleRate(float value) {
  sampleRate = value;

  // Set the sample rate for each filter
  for (auto& combFilter : combFilters) {
    combFilter.setSampleRate(sampleRate);
  }
  
  for (auto& allPassFilter : allPassFilters) {
    allPassFilter.setSampleRate(sampleRate);
  }
}

void Reverb::setMix(float value) {
  // Ensure mix is between 0.0 and 1.0
  mix.setTargetValue(std::clamp(value, 0.0f, 1.0f));
}

void Reverb::setDecay(float value) {
  // NOTE: We treat depth as the base value
  // and set each comb filter's feedback from offsets
  decay.setTargetValue(value);
  
  // make sure the base feedback is within range
  float decayValue = decay.getNextValue();
  for (auto& combFilter : combFilters) {
    combFilter.setFeedback(decayValue);
  }
}

void Reverb::prepare(float samplingRate) {
  sampleRate = samplingRate;
  
  // Smoothed value setup
  mix.reset(sampleRate, 0.05);
  setMix(0.8f);
  
  // Same for decay
  decay.reset(sampleRate, 0.001);
  setDecay(2.5f);

  // Set the delay time and feedback for each comb filter
  float combFilterDelayTimes[4] = { 38.2540f, 36.3039f, 39.1f, 45.1f };
  
  for (int i = 0; i < combFilters.size(); i++) {
    combFilters[i].setDelayTime(combFilterDelayTimes[i]);
    combFilters[i].setFeedback(decay.getNextValue());
    if (i == 0)
      combFilters[i].prepare(sampleRate, false);
    else if (i == 1)
      combFilters[i].prepare(sampleRate, true);
    else
      combFilters[i].prepare(sampleRate, i % 2 == 0);
  }
  
  allPassFilters[0].setDelayTime(7.8685f);
  allPassFilters[0].setFeedback(0.7f);
  
  allPassFilters[1].setDelayTime(2.5624f);
  allPassFilters[1].setFeedback(0.7f);
  
  for (auto& allPassFilter : allPassFilters) {
    allPassFilter.prepare(sampleRate);
  }
}

void Reverb::process(juce::AudioBuffer<float>& buffer) {
  int numSamples = buffer.getNumSamples();
  int numChannels = buffer.getNumChannels();

  // Process the input sample through each comb filter
  // NOTE:: Since the comb filters are in parallel, we have to
  // process each comb filter separately on the input sample
  // and then mix the output samples together
  juce::AudioBuffer<float> wetBuffer(buffer.getNumChannels(),
                                     buffer.getNumSamples());
  wetBuffer.clear();
  wetBuffer.makeCopyOf(buffer);
  
  for (auto channel = 0; channel < numChannels; ++channel) {
    
    auto* channelData = buffer.getWritePointer(channel);
    auto* changedData = wetBuffer.getReadPointer(channel);
    
    for (int i = 0; i < numSamples; ++i) {
      float mixVal = mix.getNextValue();
      
      channelData[i] = (1.0f - mixVal) * channelData[i] + mixVal * changedData[i];
    }
  }
}
