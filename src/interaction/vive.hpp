#ifndef VIVE_HPP
#define VIVE_HPP

#include <functional>
#include "al/ui/al_Parameter.hpp"
#include "al/ui/al_ParameterServer.hpp"
#include "../audio/spatialAgent.hpp"  // Include SpatialAgent

void rayEvent(al::Rayd ray, al::Vec3f vel, std::string event, std::vector<al::PositionedVoice*>& agents, al::Nav& nav){
    // std::cout << "Ray event: " << event << std::endl;

    // Vec3f vel = l->getPinchVelocity(eIndex) * .06f;
    // Vec3f headPos = ledPos[1]; // A B C
    // Rayf rayS(headPos, l->pos[eThumbTip] - headPos ); // ray pointing in direction of head to thumb   
    
    float t = ray.intersectAllosphere(); // get t on surface of allosphere screen
    al::Vec3d p = nav.quat().rotate( ray(t) ); // rotate point on allosphere to match current nav orientation (check this)
    al::Rayd rayS( nav.pos() , nav.pos() + p ); // ray from sphere center (camera location) to intersected location

    // t = ray.intersectCylinderXZ(RADIUS); // intersect with fabric cylinder approximate
    // p = ray(t);
    // state().cursorPose.pos() = p;

    // Vec3f p;
    // float t = ray.intersectQuad();
    
    for(auto* agent : agents){
      SpatialAgent* spatialAgent = dynamic_cast<SpatialAgent*>(agent);
      if(!spatialAgent) continue;
      
      float t_val = rayS.intersectSphere(spatialAgent->pose().pos(), .5f);  // Use agent's position, radius 0.5
      if( t_val < 0 ){
        // spatialAgent->mPickableMesh.selected = false;
        continue;
      }

      p = rayS(t_val);
      // state().cursorPose.pos() = p;
      spatialAgent->mPickableMesh.selected = true;

      if(event == "drag"){
        // Move the agent's position based on velocity
        al::Vec3f newPos = spatialAgent->pose().pos() + vel * 0.01f;  // Scale velocity
        spatialAgent->setPose(al::Pose(newPos));
        spatialAgent->mPickableMesh.pose = al::Pose(newPos);
        // Update spherical coordinates
        float az, el, dist;
        cartesianToSpherical(newPos, az, el, dist);
        spatialAgent->mAzimuth.set(az);
        spatialAgent->mElevation.set(el);
        spatialAgent->mDistance.set(dist);
      }
      if(event == "cut"){
        // For cut, perhaps mute or reset position
        spatialAgent->setPose(al::Pose(al::Vec3f(0,0,0)));
        spatialAgent->mPickableMesh.pose = al::Pose(al::Vec3f(0,0,0));
        spatialAgent->mAzimuth.set(0);
        spatialAgent->mElevation.set(0);
        spatialAgent->mDistance.set(1);
      }
    }

    // for(int i=0; i < fabric->links.size(); i++){
    //   Link *l = fabric->links[i];
    
    //   if( event == "cut"){ //l->isPinched(eMiddle) ){ //&& distSqr < .01f ){
    //     // osc::Send(12001, "192.168.0.255").send("/tear", i);
    //     state().torn[i] = true;
    //     // particle->links.clear();
    //   }
    // }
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
    if(leftTear.get())
      rayEvent(ray, leftVel.get(), "cut", agents, nav);
    else if(leftGrab.get())
      rayEvent(ray, leftVel.get()*0.13, "drag", agents, nav);
    else
      rayEvent(ray, leftVel.get(), "point", agents, nav);
    
    p = rightPose.get();
    ray = al::Rayd(p.pos(), -p.quat().toVectorZ());
    
    if(rightTear.get())
      rayEvent(ray, rightVel.get(), "cut", agents, nav);
    else if(rightGrab.get())
      rayEvent(ray, rightVel.get()*0.13, "drag", agents, nav);
    else
      rayEvent(ray, rightVel.get(), "point", agents, nav);
  }

};


#endif // VIVE_HPP