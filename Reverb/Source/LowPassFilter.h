/*
  ==============================================================================

    LowpassFilter.h
    Created: 4 May 2025 7:47:06pm
    Author:  Caleb

  ==============================================================================
*/

#pragma once

class LowPassFilter {
public:
  void prepare(float cutoff);
  void setCutoff(float value);
  void process();
private:
  float cutoff;
  float lastOutput;
}
