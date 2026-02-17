// Single macro to switch between desktop and Allosphere configurations
#define DESKTOP

#ifdef DESKTOP
  // Desktop configuration
  #define SAMPLE_RATE 48000
  #define AUDIO_CONFIG SAMPLE_RATE, 128, 2, 10
  #define SPATIALIZER_TYPE al::AmbisonicsSpatializer
  #define SPEAKER_LAYOUT al::StereoSpeakerLayout()
#else
  // Allosphere configuration
  #define SAMPLE_RATE 44100
  #define AUDIO_CONFIG SAMPLE_RATE, 256, 60, 10
  #define SPATIALIZER_TYPE al::Dbap
  #define SPEAKER_LAYOUT al::AlloSphereSpeakerLayoutCompensated()
#endif

// AlloLib includes
#include "al/app/al_DistributedApp.hpp"
#include "al/sound/al_Speaker.hpp"
#include "al/sound/al_Spatializer.hpp"
#include "al/sound/al_Ambisonics.hpp"
#include "al/sound/al_Dbap.hpp"
#include "al/sphere/al_AlloSphereSpeakerLayout.hpp"

// Gamma for sample playback
#include "Gamma/SamplePlayer.h"

// Local includes
#include "audio/audioManager.hpp"
#include "audio/channelStrip.hpp"
#include "interaction/vive.hpp"

class SpatializationDemo : public al::DistributedApp {
private:
  // Audio engine, handles spatialization and distribution over network
  AudioManager<ChannelStrip> mAudioManager;

  // Vive interaction
  ViveInterface viveInterface;

  gam::SamplePlayer<float, gam::ipl::Cubic, gam::phsInc::Loop> player[10];
  std::vector<std::string> names;

  // reference sphere for audio source positions
  al::Mesh mSphereReference;

public:
  void onInit() override {

    this->nav().set(al::Nav(10.f));
    this->nav().faceToward(al::Vec3d(0, 0, 0));

    // Load audio files from audio/ directory
    player[0].load("../audio/Vocals1.wav");
    player[1].load("../audio/Guitar1.wav");
    player[2].load("../audio/Bass1.wav");
    player[3].load("../audio/Drums1.wav");
    player[4].load("../audio/Vocals2.wav");
    player[5].load("../audio/Guitar2.wav");
    player[6].load("../audio/Bass2.wav");
    player[7].load("../audio/Drums2.wav");
    player[8].load("../audio/Guitar3.wav");
    player[9].load("../audio/Guitar4.wav");

    names.push_back("Vocals1");
    names.push_back("Guitar1");
    names.push_back("Bass1");
    names.push_back("Drums1");
    names.push_back("Vocals2");
    names.push_back("Guitar2");
    names.push_back("Bass2");
    names.push_back("Drums2");
    names.push_back("Guitar3");
    names.push_back("Guitar4");

    // TODO: encapsulate this in a function
    auto speakers = SPEAKER_LAYOUT;
    mAudioManager.scene()->setSpatializer<SPATIALIZER_TYPE>(speakers);
    mAudioManager.scene()->distanceAttenuation().law(al::ATTEN_NONE);
    mAudioManager.scene()->registerSynthClass<ChannelStrip>();
    registerDynamicScene(*mAudioManager.scene());
    mAudioManager.scene()->verbose(true);

    // Set fixed listener pose at origin (0,0,0)
    mAudioManager.setListenerPose(al::Pose(al::Vec3f(0, 0, 0)));

    // Add sound agents
    for (unsigned i = 0; i < 10; i++) {
      mAudioManager.addAgent(names[i].c_str());
      mAudioManager.agents()->at(i)->mInputChannel = i;
    }

    // Position agents in 3D space
    mAudioManager.agents()->at(0)->set(0.0, 90.0, 7.5, 1.0);  // Vocals1
    mAudioManager.agents()->at(1)->set(0.0, 90.0, 5.0, 1.0);  // Guitar1
    mAudioManager.agents()->at(2)->set(0.0, -90.0, 5.0, 1.0); // Bass1
    mAudioManager.agents()->at(3)->set(0.0, -90.0, 1.0, 1.0); // Drums1
    mAudioManager.agents()->at(4)->set(0.0, 90.0, 3.5, 1.0);  // Vocals2
    mAudioManager.agents()->at(5)->set(0.0, 30.0, 8.0, 1.0);  // Guitar2
    mAudioManager.agents()->at(6)->set(120.0, 30.0, 8.0, 1.0); // Bass2
    mAudioManager.agents()->at(7)->set(240.0, 30.0, 8.0, 1.0); // Drums2
    mAudioManager.agents()->at(8)->set(60.0, 30.0, 6.0, 1.0);  // Guitar3
    mAudioManager.agents()->at(9)->set(180.0, 30.0, 6.0, 1.0); // Guitar4

    // prepare audio engine
    mAudioManager.prepare(audioIO());

    // Initialize Vive interface
    viveInterface.init(parameterServer());

    // prepare reference sphere
    al::addSphere(mSphereReference, 15);
    mSphereReference.primitive(al::Mesh::LINES);
  }

  void onCreate() override {
    // Set up GUI windows
    al::imguiInit();

    // Set camera position and orientation
    nav().pos(al::Vec3d(35, 0.000000, 49));
    nav().quat(al::Quatd(1.0, 0.000000, 0.325568, 0.000000));

    std::cout << "3D Sound Spatialization Demo:" << std::endl;
    std::cout << "  1. Click on a sound source to show its control panel" << std::endl;
    std::cout << "  2. Click and drag objects to move them in space" << std::endl;
    std::cout << "  3. Camera can be moved with arrow keys (view only, doesn't affect audio)" << std::endl;
  }

  void onSound(al::AudioIOData& io) override {

    // Write audio files to input channels to simulate audio input
    for (auto sample = 0; sample < io.framesPerBuffer(); sample++) {
      float input[10];
      for (auto index = 0; index < 10; index++) {
        input[index] = player[index]();
        io.inW(index, sample) = input[index];
      }
    }

    mAudioManager.processAudio(io);
  }

  void onAnimate(double dt) override {
    mAudioManager.update();
    if (isPrimary()) {
      auto& agents = *mAudioManager.agents();
      std::vector<al::PositionedVoice*> posAgents(agents.begin(), agents.end());
      viveInterface.updateTracking(posAgents, nav());
    }
  }

  void onDraw(al::Graphics& g) override {
    g.lens().eyeSep(0.0); // disable stereo rendering
    g.clear(0.0);
    al::gl::depthTesting(true);

    mAudioManager.draw(g);
    mAudioManager.drawGUI(g);
    viveInterface.drawPointingMarkers(g, nav());

    g.color(1.0);
    g.draw(mSphereReference);
  }

  // Mouse event handling
  bool onMouseMove(const al::Mouse& m) override {
    mAudioManager.onMouseMove(graphics(), m, width(), height());
    return true;
  }

  bool onMouseDown(const al::Mouse& m) override {
    mAudioManager.onMouseDown(graphics(), m, width(), height());
    return true;
  }

  bool onMouseDrag(const al::Mouse& m) override {
    mAudioManager.onMouseDrag(graphics(), m, width(), height());
    return true;
  }

  bool onMouseUp(const al::Mouse& m) override {
    mAudioManager.onMouseUp(graphics(), m, width(), height());
    return true;
  }

};

int main() {
  SpatializationDemo app;
  app.title("Spatialization Demo");
  app.configureAudio(AUDIO_CONFIG);
  app.start();
  return 0;
}