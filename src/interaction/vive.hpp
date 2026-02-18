#ifndef VIVE_HPP
#define VIVE_HPP

#include "../audio/spatialAgent.hpp" // Include SpatialAgent
#include "al/graphics/al_Graphics.hpp"
#include "al/graphics/al_Shapes.hpp"
#include "al/ui/al_Parameter.hpp"
#include "al/ui/al_ParameterServer.hpp"
#include <cmath>
#include <cstddef>
#include <functional>

void rayEvent(al::Rayd ray, al::Vec3f vel, std::string event,
              std::vector<al::PositionedVoice *> &agents, al::Nav &nav) {
  // std::cout << "Ray event: " << event << std::endl;

  float t = ray.intersectAllosphere(); // get t on surface of allosphere screen
  al::Vec3d p =
      nav.quat().rotate(ray(t)); // rotate point on allosphere to match current
                                 // nav orientation (check this)
  al::Rayd rayS(al::Vec3d(0, 0, 0),
                p); // ray from sphere center to intersected location

  for (auto *agent : agents) {
    SpatialAgent *spatialAgent = dynamic_cast<SpatialAgent *>(agent);
    if (!spatialAgent)
      continue;

    float t_val = rayS.intersectSphere(spatialAgent->pose().pos(),
                                       .5f); // Use agent's position, radius 0.5
    if (t_val < 0) {
      // spatialAgent->mPickableMesh.selected = false;
      continue;
    }

    p = ray(t_val);
    spatialAgent->mPickableMesh.selected = true;
    std::cout << "Intersected agent: " << spatialAgent->name() << std::endl;

    if (event == "drag") {
      std::cout << "Dragging agent: " << spatialAgent->name() << std::endl;
      // Move the agent's position based on velocity
      // al::Vec3f newPos = spatialAgent->pose().pos() + vel * 0.01f;  // Scale
      // velocity
      al::Vec3f newPos =
          spatialAgent->pose().pos() + vel; // Don't scale velocity
      spatialAgent->setPose(al::Pose(newPos));
      // std::cout << "Dragging agent to: " << newPos << std::endl;
      spatialAgent->mPickableMesh.pose = al::Pose(newPos);
      // Update spherical coordinates
      float az, el, dist;
      // cartesianToSpherical(newPos, az, el, dist);
      // spatialAgent->mAzimuth.set(az);
      // spatialAgent->mElevation.set(el);
      // spatialAgent->mDistance.set(dist);
    }

    if (event == "cut") {
      std::cout << "Cut event not implemented for agents yet." << std::endl;
    }
  }
}

class ViveInterface {
private:
  static constexpr size_t kNumControllers = 2;

public:
  struct MarkerState {
    float x[kNumControllers]{};
    float y[kNumControllers]{};
    float z[kNumControllers]{};
    bool visible[kNumControllers]{};
  };

private:
  al::ParameterPose leftPose{"leftPose", "controller"};
  al::ParameterVec3 leftVel{"leftVel", "controller"};
  al::ParameterBool leftGrab{"leftGrab", "controller"};
  al::ParameterBool leftTear{"leftTear", "controller"};

  al::ParameterPose rightPose{"rightPose", "controller"};
  al::ParameterVec3 rightVel{"rightVel", "controller"};
  al::ParameterBool rightGrab{"rightGrab", "controller"};
  al::ParameterBool rightTear{"rightTear", "controller"};

  al::Mesh markerMesh;
  MarkerState mMarkerState;

  bool rayIntersectionPoint(const al::Pose &controllerPose, const al::Nav &nav,
                            al::Vec3d &point) const {
    al::Rayd ray(controllerPose.pos(), -controllerPose.quat().toVectorZ());
    const double t = ray.intersectAllosphere();
    if (!std::isfinite(t) || t <= 0.0) {
      return false;
    }
    point = nav.quat().rotate(ray(t));
    return true;
  }

  void updateMarkerForController(size_t controllerIndex,
                                 const al::Pose &controllerPose,
                                 const al::Nav &nav) {
    al::Vec3d point;
    const bool visible = rayIntersectionPoint(controllerPose, nav, point);
    mMarkerState.visible[controllerIndex] = visible;
    if (visible) {
      mMarkerState.x[controllerIndex] = point.x;
      mMarkerState.y[controllerIndex] = point.y;
      mMarkerState.z[controllerIndex] = point.z;
    }
  }

public:
  ViveInterface() {
    al::addSphere(markerMesh, 0.2f, 8, 8);
    markerMesh.primitive(al::Mesh::LINE_STRIP);
  }

  void init(al::ParameterServer &server) {
    server << leftPose << leftVel << leftGrab << leftTear << rightPose
           << rightVel << rightGrab << rightTear;
  }

  const MarkerState &markerState() const { return mMarkerState; }

  void drawPointingMarkers(al::Graphics &g, const al::Nav &nav) {
    al::Vec3d point;

    if (rayIntersectionPoint(leftPose.get(), nav, point)) {
      g.pushMatrix();
      g.translate(point);
      g.color(1.0f, 0.2f, 0.2f);
      g.draw(markerMesh);
      g.popMatrix();
    }

    if (rayIntersectionPoint(rightPose.get(), nav, point)) {
      g.pushMatrix();
      g.translate(point);
      g.color(0.2f, 0.8f, 1.0f);
      g.draw(markerMesh);
      g.popMatrix();
    }
  }

  void updateTracking(std::vector<al::PositionedVoice *> &agents,
                      al::Nav &nav) {
    for (auto *agent : agents) {
      SpatialAgent *spatialAgent = dynamic_cast<SpatialAgent *>(agent);
      if (spatialAgent)
        spatialAgent->mPickableMesh.selected = false;
    }

    auto p = leftPose.get();
    updateMarkerForController(0, p, nav);
    auto ray = al::Rayd(p.pos(), -p.quat().toVectorZ());
    if (leftTear) {
      rayEvent(ray, leftVel.get(), "cut", agents, nav);
    } else if (leftGrab) {
      rayEvent(ray, leftVel.get() * 0.13, "drag", agents, nav);
    } else {
      rayEvent(ray, leftVel.get(), "point", agents, nav);
    }

    p = rightPose.get();
    updateMarkerForController(1, p, nav);
    ray = al::Rayd(p.pos(), -p.quat().toVectorZ());

    if (rightTear) {
      rayEvent(ray, rightVel.get(), "cut", agents, nav);
    } else if (rightGrab) {
      rayEvent(ray, rightVel.get() * 0.13, "drag", agents, nav);
    } else {
      rayEvent(ray, rightVel.get(), "point", agents, nav);
    }
  }
};

#endif // VIVE_HPP
