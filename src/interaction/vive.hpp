#ifndef VIVE_HPP
#define VIVE_HPP

#include <functional>
#include "al/ui/al_Parameter.hpp"
#include "al/ui/al_ParameterServer.hpp"
#include "../audio/spatialAgent.hpp"  // Include SpatialAgent

void rayEvent(al::Rayd ray, al::Vec3f vel, std::string event, std::vector<al::PositionedVoice*>& agents, al::Nav& nav){
  // std::cout << "Ray event: " << event << std::endl;
    
  float t = ray.intersectAllosphere(); // get t on surface of allosphere screen
  al::Vec3d p = nav.quat().rotate( ray(t) ); // rotate point on allosphere to match current nav orientation (check this)
  al::Rayd rayS( al::Vec3d(0,0,0), p ); // ray from sphere center to intersected location
  
  for(auto* agent : agents){
    SpatialAgent* spatialAgent = dynamic_cast<SpatialAgent*>(agent);
    if(!spatialAgent) continue;
    
    float t_val = rayS.intersectSphere(spatialAgent->pose().pos(), .5f);  // Use agent's position, radius 0.5
    if ( t_val < 0 ) {
      // spatialAgent->mPickableMesh.selected = false;
      continue;
    }

    p = ray(t_val);
    spatialAgent->mPickableMesh.selected = true;
    std::cout << "Intersected agent: " << spatialAgent->name() << std::endl;

    if (event == "drag"){
      std::cout << "Dragging agent: " << spatialAgent->name() << std::endl;
      // Move the agent's position based on velocity
      // al::Vec3f newPos = spatialAgent->pose().pos() + vel * 0.01f;  // Scale velocity
      al::Vec3f newPos = spatialAgent->pose().pos() - vel;  // Don't scale velocity
      spatialAgent->setPose(al::Pose(newPos));
      // std::cout << "Dragging agent to: " << newPos << std::endl;
      spatialAgent->mPickableMesh.pose = al::Pose(newPos);
      // Update spherical coordinates
      float az, el, dist;
      cartesianToSpherical(newPos, az, el, dist);
      spatialAgent->mAzimuth.set(az);
      spatialAgent->mElevation.set(el);
      spatialAgent->mDistance.set(dist);
    }

    if(event == "cut"){
      std::cout << "Cut event not implemented for agents yet." << std::endl;
    }
  }
}

class ViveInterface {
private:
  al::ParameterPose leftPose{"leftPose", "controller"};
  al::ParameterVec3 leftVel{"leftVel", "controller"};
  al::ParameterBool leftGrab{"leftGrab", "controller"};
  al::ParameterBool leftTear{"leftTear", "controller"};

  al::ParameterPose rightPose{"rightPose", "controller"};
  al::ParameterVec3 rightVel{"rightVel", "controller"};
  al::ParameterBool rightGrab{"rightGrab", "controller"};
  al::ParameterBool rightTear{"rightTear", "controller"};

public:
  
  void init(al::ParameterServer& server) {
    server << leftPose << leftVel << leftGrab << leftTear
           << rightPose << rightVel << rightGrab << rightTear;
  }

  void updateTracking(std::vector<al::PositionedVoice*>& agents, al::Nav& nav) {
    for(auto* agent : agents){
      SpatialAgent* spatialAgent = dynamic_cast<SpatialAgent*>(agent);
      if(spatialAgent) spatialAgent->mPickableMesh.selected = false;
    }

    auto p = leftPose.get();
    auto ray = al::Rayd(p.pos(), -p.quat().toVectorZ());
    if (leftTear) {
      rayEvent(ray, leftVel.get(), "cut", agents, nav);
    }
    else if (leftGrab) {
      rayEvent(ray, leftVel.get()*0.13, "drag", agents, nav);
    }
    else {
      rayEvent(ray, leftVel.get(), "point", agents, nav);
    }
    
    p = rightPose.get();
    ray = al::Rayd(p.pos(), -p.quat().toVectorZ());
    
    if (rightTear) {
      rayEvent(ray, rightVel.get(), "cut", agents, nav);
    }
    else if (rightGrab) {
      rayEvent(ray, rightVel.get()*0.13, "drag", agents, nav);
    }
    else {
      rayEvent(ray, rightVel.get(), "point", agents, nav);
    }
  }

};


#endif // VIVE_HPP