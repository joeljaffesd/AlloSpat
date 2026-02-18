// Single macro to switch between desktop and Allosphere configurations
// #define DESKTOP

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
#include "al/graphics/al_Font.hpp"
#include "al/graphics/al_Shapes.hpp"
#include "al/sound/al_Ambisonics.hpp"
#include "al/sound/al_Dbap.hpp"
#include "al/sound/al_Spatializer.hpp"
#include "al/sound/al_Speaker.hpp"
#include "al/sphere/al_AlloSphereSpeakerLayout.hpp"
#include "al_ext/statedistribution/al_CuttleboneDomain.hpp"
#include "al_ext/statedistribution/al_CuttleboneStateSimulationDomain.hpp"

// Gamma for sample playback
#include "Gamma/SamplePlayer.h"

// Local includes
#include <array>
#include <cstddef>
#include <cstdint>

#include "audio/audioManager.hpp"
#include "audio/channelStrip.hpp"
#include "interaction/vive.hpp"

namespace {
constexpr size_t kNumSources = 4;
constexpr size_t kNumControllers = 2;

struct SharedState {
  float sourceX[kNumSources]{};
  float sourceY[kNumSources]{};
  float sourceZ[kNumSources]{};
  float sourceH[kNumSources]{};
  float sourceS[kNumSources]{};
  float sourceV[kNumSources]{};
  uint8_t sourceSelected[kNumSources]{};

  float markerX[kNumControllers]{};
  float markerY[kNumControllers]{};
  float markerZ[kNumControllers]{};
  uint8_t markerVisible[kNumControllers]{};
};
} // namespace

class SpatializationDemo : public al::DistributedAppWithState<SharedState> {
private:
  // Audio engine, handles spatialization and distribution over network
  AudioManager<ChannelStrip> mAudioManager;

  // Vive interaction
  ViveInterface viveInterface;

  gam::SamplePlayer<float, gam::ipl::Cubic, gam::phsInc::Loop> player[10];
  std::vector<std::string> names;

  // reference sphere for audio source positions
  al::Mesh mSphereReference;

  // Secondary-only visual replicas (no SpatialAgent usage)
  std::vector<al::Mesh> mSecondarySourceMeshes;
  std::vector<al::Vec3f> mSecondarySourcePositions;
  std::vector<al::HSV> mSecondarySourceColors;
  std::vector<bool> mSecondarySourceSelected;
  std::vector<al::Mesh> mSecondaryMarkerMeshes;
  std::array<al::Vec3f, kNumControllers> mSecondaryMarkerPositions;
  std::array<bool, kNumControllers> mSecondaryMarkerVisible{};
  al::FontRenderer mSecondaryFont;

public:
  void onInit() override {

    auto cuttleboneDomain =
        al::CuttleboneStateSimulationDomain<SharedState>::enableCuttlebone(
            this);
    if (!cuttleboneDomain) {
      std::cerr << "ERROR: Could not start Cuttlebone. Quitting." << std::endl;
      this->quit();
    }

    if (isPrimary()) {
      this->nav().set(al::Nav(10.f));
      this->nav().faceToward(al::Vec3d(0, 0, 0));
    }

    // Load audio files from audio/ directory
    player[0].load("../audio/string1.wav");
    player[1].load("../audio/string2.wav");
    player[2].load("../audio/string3.wav");
    player[3].load("../audio/string4.wav");
    // player[0].load("../audio/Vocals1.wav");
    // player[1].load("../audio/Guitar1.wav");
    // player[2].load("../audio/Bass1.wav");
    // player[3].load("../audio/Drums1.wav");
    // player[4].load("../audio/Vocals2.wav");
    // player[5].load("../audio/Guitar2.wav");
    // player[6].load("../audio/Bass2.wav");
    // player[7].load("../audio/Drums2.wav");
    // player[8].load("../audio/Guitar3.wav");
    // player[9].load("../audio/Guitar4.wav");
    //
    names.push_back("strings1");
    names.push_back("strings2");
    names.push_back("strings3");
    names.push_back("strings4");
    // names.push_back("Vocals1");
    // names.push_back("Guitar1");
    // names.push_back("Bass1");
    // names.push_back("Drums1");
    // names.push_back("Vocals2");
    // names.push_back("Guitar2");
    // names.push_back("Bass2");
    // names.push_back("Drums2");
    // names.push_back("Guitar3");
    // names.push_back("Guitar4");

    setupSecondaryVisuals();

    if (isPrimary()) {
      auto speakers = SPEAKER_LAYOUT;
      mAudioManager.scene()->setSpatializer<SPATIALIZER_TYPE>(speakers);
      mAudioManager.scene()->distanceAttenuation().law(al::ATTEN_NONE);
      mAudioManager.scene()->registerSynthClass<ChannelStrip>();
      mAudioManager.scene()->verbose(true);

      mAudioManager.setListenerPose(al::Pose(al::Vec3f(0, 0, 0)));

      for (unsigned i = 0; i < kNumSources; i++) {
        mAudioManager.addAgent(names[i].c_str());
        mAudioManager.agents()->at(i)->mInputChannel = i;
      }

      mAudioManager.agents()->at(0)->set(0.0, 90.0, 7.5, 1.0);  // Vocals1
      mAudioManager.agents()->at(1)->set(0.0, 90.0, 5.0, 1.0);  // Guitar1
      mAudioManager.agents()->at(2)->set(0.0, -90.0, 5.0, 1.0); // Bass1
      mAudioManager.agents()->at(3)->set(0.0, -90.0, 1.0, 1.0); // Drums1
      // mAudioManager.agents()->at(4)->set(0.0, 90.0, 3.5, 1.0);   // Vocals2
      // mAudioManager.agents()->at(5)->set(0.0, 30.0, 8.0, 1.0);   // Guitar2
      // mAudioManager.agents()->at(6)->set(120.0, 30.0, 8.0, 1.0); // Bass2
      // mAudioManager.agents()->at(7)->set(240.0, 30.0, 8.0, 1.0); // Drums2
      // mAudioManager.agents()->at(8)->set(60.0, 30.0, 6.0, 1.0);  // Guitar3
      // mAudioManager.agents()->at(9)->set(180.0, 30.0, 6.0, 1.0); // Guitar4

      mAudioManager.prepare(audioIO());
      viveInterface.init(parameterServer());
    }

    // prepare reference sphere
    al::addSphere(mSphereReference, 15);
    mSphereReference.primitive(al::Mesh::LINES);
  }

  void onCreate() override {
    // Set up GUI windows
    al::imguiInit();

    // Set camera position and orientation
    if (isPrimary()) {
      nav().pos(al::Vec3d(35, 0.000000, 49));
      nav().quat(al::Quatd(1.0, 0.000000, 0.325568, 0.000000));
    }

    std::cout << "3D Sound Spatialization Demo:" << std::endl;
    std::cout << "  1. Click on a sound source to show its control panel"
              << std::endl;
    std::cout << "  2. Click and drag objects to move them in space"
              << std::endl;
    std::cout << "  3. Camera can be moved with arrow keys (view only, doesn't "
                 "affect audio)"
              << std::endl;
  }

  void onSound(al::AudioIOData &io) override {
    if (!isPrimary()) {
      io.zeroOut();
      return;
    }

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
    if (isPrimary()) {
      mAudioManager.update(dt);
      auto &agents = *mAudioManager.agents();
      std::vector<al::PositionedVoice *> posAgents(agents.begin(),
                                                   agents.end());
      viveInterface.updateTracking(posAgents, nav());
      writeSharedState();
    } else {
      readSharedState();
    }
  }

  void onDraw(al::Graphics &g) override {
    g.lens().eyeSep(0.0); // disable stereo rendering
    g.clear(0.0);
    al::gl::depthTesting(true);

    if (isPrimary()) {
      mAudioManager.draw(g);
      mAudioManager.drawGUI(g);
    } else {
      drawSecondaryVisuals(g);
    }

    drawMarkersFromState(g);

    g.color(1.0);
    g.draw(mSphereReference);
  }

private:
  void setupSecondaryVisuals() {
    mSecondarySourceMeshes.resize(kNumSources);
    mSecondarySourcePositions.resize(kNumSources, al::Vec3f(0.0f));
    mSecondarySourceColors.resize(kNumSources, al::HSV(0.0f, 1.0f, 1.0f));
    mSecondarySourceSelected.resize(kNumSources, false);

    for (auto &mesh : mSecondarySourceMeshes) {
      al::addSphere(mesh, 0.3f, 12, 12);
      mesh.primitive(al::Mesh::LINE_STRIP);
    }

    mSecondaryMarkerMeshes.resize(kNumControllers);
    for (auto &mesh : mSecondaryMarkerMeshes) {
      al::addSphere(mesh, 0.2f, 8, 8);
      mesh.primitive(al::Mesh::LINE_STRIP);
    }

    mSecondaryFont.load(al::Font::defaultFont().c_str(), 32, 1024);
  }

  void writeSharedState() {
    auto &shared = state();
    auto *agents = mAudioManager.agents();

    for (size_t i = 0; i < kNumSources; ++i) {
      if (i < agents->size()) {
        const auto pos = agents->at(i)->pose().pos();
        shared.sourceX[i] = pos.x;
        shared.sourceY[i] = pos.y;
        shared.sourceZ[i] = pos.z;
        shared.sourceH[i] = agents->at(i)->color.h;
        shared.sourceS[i] = agents->at(i)->color.s;
        shared.sourceV[i] = agents->at(i)->color.v;
        shared.sourceSelected[i] =
            agents->at(i)->mPickableMesh.selected ? 1 : 0;
      } else {
        shared.sourceX[i] = 0.0f;
        shared.sourceY[i] = 0.0f;
        shared.sourceZ[i] = 0.0f;
        shared.sourceH[i] = 0.0f;
        shared.sourceS[i] = 1.0f;
        shared.sourceV[i] = 1.0f;
        shared.sourceSelected[i] = 0;
      }
    }

    const auto &markerState = viveInterface.markerState();
    for (size_t i = 0; i < kNumControllers; ++i) {
      shared.markerX[i] = markerState.x[i];
      shared.markerY[i] = markerState.y[i];
      shared.markerZ[i] = markerState.z[i];
      shared.markerVisible[i] = markerState.visible[i] ? 1 : 0;
    }
  }

  void readSharedState() {
    auto &shared = state();
    for (size_t i = 0; i < kNumSources; ++i) {
      mSecondarySourcePositions[i] =
          al::Vec3f(shared.sourceX[i], shared.sourceY[i], shared.sourceZ[i]);
      mSecondarySourceColors[i] =
          al::HSV(shared.sourceH[i], shared.sourceS[i], shared.sourceV[i]);
      mSecondarySourceSelected[i] = shared.sourceSelected[i] != 0;
    }

    for (size_t i = 0; i < kNumControllers; ++i) {
      mSecondaryMarkerPositions[i] =
          al::Vec3f(shared.markerX[i], shared.markerY[i], shared.markerZ[i]);
      mSecondaryMarkerVisible[i] = shared.markerVisible[i] != 0;
    }
  }

  void drawSecondaryVisuals(al::Graphics &g) {
    for (size_t i = 0; i < mSecondarySourceMeshes.size(); ++i) {
      g.pushMatrix();
      g.translate(mSecondarySourcePositions[i]);
      if (mSecondarySourceSelected[i]) {
        g.color(1.0f, 1.0f, 0.0f);
      } else {
        g.color(mSecondarySourceColors[i]);
      }
      g.draw(mSecondarySourceMeshes[i]);
      g.popMatrix();

      mSecondaryFont.write(names[i].c_str());
      mSecondaryFont.renderAt(g, mSecondarySourcePositions[i] +
                                     al::Vec3d(0.0, 0.35, 0.0));
      g.blending(false);
    }
  }

  void drawMarkersFromState(al::Graphics &g) {
    if (isPrimary()) {
      auto &shared = state();
      for (size_t i = 0; i < kNumControllers; ++i) {
        mSecondaryMarkerPositions[i] =
            al::Vec3f(shared.markerX[i], shared.markerY[i], shared.markerZ[i]);
        mSecondaryMarkerVisible[i] = shared.markerVisible[i] != 0;
      }
    }

    for (size_t i = 0; i < kNumControllers; ++i) {
      if (!mSecondaryMarkerVisible[i]) {
        continue;
      }
      g.pushMatrix();
      g.translate(mSecondaryMarkerPositions[i]);
      if (i == 0) {
        g.color(1.0f, 0.2f, 0.2f);
      } else {
        g.color(0.2f, 0.8f, 1.0f);
      }
      g.draw(mSecondaryMarkerMeshes[i]);
      g.popMatrix();
    }
  }

  // Mouse event handling
  bool onMouseMove(const al::Mouse &m) override {
    if (!isPrimary()) {
      return false;
    }
    mAudioManager.onMouseMove(graphics(), m, width(), height());
    return true;
  }

  bool onMouseDown(const al::Mouse &m) override {
    if (!isPrimary()) {
      return false;
    }
    mAudioManager.onMouseDown(graphics(), m, width(), height());
    return true;
  }

  bool onMouseDrag(const al::Mouse &m) override {
    if (!isPrimary()) {
      return false;
    }
    mAudioManager.onMouseDrag(graphics(), m, width(), height());
    return true;
  }

  bool onMouseUp(const al::Mouse &m) override {
    if (!isPrimary()) {
      return false;
    }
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
