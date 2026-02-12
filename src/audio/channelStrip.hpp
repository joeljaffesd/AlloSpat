#ifndef EOYS_CHANNEL_STRIP
#define EOYS_CHANNEL_STRIP

#ifndef SAMPLE_RATE
#define SAMPLE_RATE 48000
#endif

#include "spatialAgent.hpp"

/**
 * @brief Simplified ChannelStrip for spatialization demo
 */
class ChannelStrip : public SpatialAgent {
public:
  al::ParameterBool enabled { "Enabled", "", true };
  al::ParameterInt mInputChannel { "Input Channel", "", 0, 0, 9 };
  al::Parameter mGain { "Gain", "", 0.f, -96.f, 12.f };
  al::Parameter mVolume { "Volume", "", 0.f, -96.f, 12.f };
  al::ParameterBundle mBasics { "Basics" }; 
  
public:

  void init() {
    mBasics << enabled << mInputChannel << mGain << mVolume;
    mGui << mBasics;
    this->registerParameters(enabled, mInputChannel, mGain, mVolume);

    SpatialAgent::init();
    registerParameters(this->mPose); // need for distributed.
  }

  // Process audio from input channel to output
  void onProcess(al::AudioIOData& io) final {
    if (!enabled) { return; }
    for (auto sample = 0; sample < io.framesPerBuffer(); sample++) {
      float input = io.in(mInputChannel, sample) * pow(10.0f, mGain / 20.0f); 
      float output = input * pow(10.0f, mVolume / 20.0f);
      io.out(0, sample) = output;
    }
  }

};
#endif // EOYS_CHANNEL_STRIP
