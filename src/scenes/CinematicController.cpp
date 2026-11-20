#include "scenes/CinematicController.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace
{
    float ease(float value)
    {
        value=std::clamp(value,0.0f,1.0f);
        return value*value*(3.0f-2.0f*value);
    }

    glm::vec3 mix(const glm::vec3& a,const glm::vec3& b,float value)
    {
        return a+(b-a)*ease(value);
    }

    float routeLength(const glm::vec3* points,size_t count)
    {
        float total=0.0f;
        for(size_t i=0;i+1<count;++i)
            total+=glm::length(points[i+1]-points[i]);
        return total;
    }

    // Follow the path by distance so short and long waypoint gaps use the same speed.
    glm::vec3 routePoint(float progress,const glm::vec3* points,size_t count)
    {
        float totalLength=0.0f;
        for(size_t i=0;i+1<count;++i)
            totalLength+=glm::length(points[i+1]-points[i]);

        float remaining=std::clamp(progress,0.0f,1.0f)*totalLength;
        for(size_t i=0;i+1<count;++i)
        {
            const glm::vec3 segment=points[i+1]-points[i];
            const float length=glm::length(segment);
            if(remaining<=length || i+2==count)
                return points[i]+segment*(length>0.0f ? remaining/length : 0.0f);
            remaining-=length;
        }
        return points[count-1];
    }

    // Estimate a centered tangent so headings turn continuously at each waypoint.
    float routeYaw(float progress,const glm::vec3* points,size_t count)
    {
        const glm::vec3 before=routePoint(std::max(0.0f,progress-0.006f),points,count);
        const glm::vec3 after=routePoint(std::min(1.0f,progress+0.006f),points,count);
        const glm::vec3 direction=after-before;
        return std::atan2(-direction.z,direction.x); // Procedural bird faces +X.
    }

    float bodyRadius(const Chicken& bird)
    {
        const glm::vec3 scale=bird.getScale();
        // The procedural torso is widest at roughly 0.57 model units.
        return 0.62f*std::max(scale.x,std::max(scale.y,scale.z));
    }

    void keepOutsideBox(Chicken& bird,float minX,float maxX,float minZ,float maxZ)
    {
        const float radius=bodyRadius(bird);
        if(radius<0.01f) return;
        glm::vec3 p=bird.getPosition();
        const float left=minX-radius,right=maxX+radius,back=minZ-radius,front=maxZ+radius;
        if(p.x<=left||p.x>=right||p.z<=back||p.z>=front) return;
        const std::array<float,4> distance={p.x-left,right-p.x,p.z-back,front-p.z};
        const auto edge=std::min_element(distance.begin(),distance.end());
        const int side=static_cast<int>(edge-distance.begin());
        if(side==0) p.x=left; else if(side==1) p.x=right;
        else if(side==2) p.z=back; else p.z=front;
        bird.setPosition(p);
    }

    void keepOutsideCircle(Chicken& bird,const glm::vec2& centre,float radius)
    {
        const float required=radius+bodyRadius(bird);
        if(required<0.02f) return;
        glm::vec3 p=bird.getPosition();
        glm::vec2 offset(p.x-centre.x,p.z-centre.y);
        const float distance=glm::length(offset);
        if(distance>=required) return;
        if(distance<0.001f) offset=glm::vec2(1.0f,0.0f);
        else offset/=distance;
        p.x=centre.x+offset.x*required;
        p.z=centre.y+offset.y*required;
        bird.setPosition(p);
    }

    void separate(Chicken& a,Chicken& b)
    {
        const float required=bodyRadius(a)+bodyRadius(b);
        if(required<0.02f) return;
        glm::vec3 pa=a.getPosition(),pb=b.getPosition();
        glm::vec2 delta(pa.x-pb.x,pa.z-pb.z);
        const float distance=glm::length(delta);
        if(distance>=required) return;
        if(distance<0.001f) delta=glm::vec2(1.0f,0.0f); else delta/=distance;
        const float correction=(required-distance)*0.5f+0.015f;
        pa.x+=delta.x*correction; pa.z+=delta.y*correction;
        pb.x-=delta.x*correction; pb.z-=delta.y*correction;
        a.setPosition(pa); b.setPosition(pb);
    }

    void resolveWorldCollisions(Chicken& bird)
    {
        // Expanded footprints act as solid walls for the animals' body radius.
        keepOutsideBox(bird,-2.35f,2.35f,-1.95f,1.95f); // Farmhouse walls and eaves.
        keepOutsideBox(bird,8.65f,17.35f,-6.25f,-5.75f); // Championship sign frame.
        keepOutsideBox(bird,-9.25f,-6.75f,-5.45f,-3.55f); // Coop walls and raised legs.

        // Fence posts and rails leave a real gate in the center.
        keepOutsideBox(bird,-6.22f,1.40f,-5.08f,-4.78f);
        keepOutsideBox(bird,5.60f,6.22f,-5.08f,-4.78f);
        keepOutsideBox(bird,-6.22f,-5.78f,-5.0f,0.8f);
        keepOutsideBox(bird,5.78f,6.22f,-5.0f,0.8f);

        // Race props and the two upright finish-gate supports are solid too.
        keepOutsideBox(bird,7.65f,7.92f,-14.12f,-13.88f);
        keepOutsideBox(bird,10.90f,11.17f,-14.12f,-13.88f);
        keepOutsideBox(bird,-5.26f,-4.74f,-13.76f,-13.24f);
        keepOutsideBox(bird,-0.26f,0.26f,-16.26f,-15.74f);
        keepOutsideBox(bird,4.74f,5.26f,-13.76f,-13.24f);
        keepOutsideBox(bird,7.05f,7.50f,-12.30f,-11.90f);
        keepOutsideBox(bird,10.95f,11.40f,-12.30f,-11.90f);
        // The two rear paddock fences are outside the racing oval and remain solid.
        keepOutsideBox(bird,-10.58f,-4.92f,-22.08f,-21.92f);
        keepOutsideBox(bird,5.92f,12.08f,-22.08f,-21.92f);

        const std::array<std::array<float,3>,10> trunks={{{-24,2,1.25f},{-18,14,1.15f},
            {-12,19,1.35f},{12,18,1.10f},{17,7,1.14f},{20,-6,1.20f},
            {23.5f,-18,1.30f},{-18.5f,-23,1.22f},{1,-21,1.0f},{-7,12,0.95f}}};
        for(const auto& tree:trunks)
            keepOutsideCircle(bird,glm::vec2(tree[0],tree[1]),0.28f*tree[2]);
    }

    void resolveAllCollisions(Chicken& baby,Chicken& adult,Chicken& family,Chicken& duck)
    {
        // The chick fades out before its adult model scales in, so these two never overlap.
        // Repeat constraints so pair separation cannot leave a bird inside a wall.
        for(int pass=0;pass<4;++pass)
        {
            resolveWorldCollisions(baby);
            resolveWorldCollisions(adult);
            resolveWorldCollisions(family);
            resolveWorldCollisions(duck);
            separate(baby,family); separate(adult,family); separate(duck,family);
            separate(adult,duck); separate(baby,adult); separate(baby,duck);
        }
        // Pair separation can nudge a bird after its first wall correction; finish with walls.
        resolveWorldCollisions(baby);
        resolveWorldCollisions(adult);
        resolveWorldCollisions(family);
        resolveWorldCollisions(duck);
    }

    struct Shot { float time; glm::vec3 camera; glm::vec3 target; };

    // Keyframes include establishing, hatch, route-follow, board, race and victory views.
    const Shot shots[] = {
        {0,{22,15,30},{0,2,-7}},
        {15,{-8,4,-10},{-8,1,-7.0f}},
        {25,{-10,3,-10},{-8,1,-7.2f}},
        {35,{-12,4,-15},{-8,1,-6.7f}},
        {42,{-10,3,-2},{-10,1,-10}},
        {50,{-17,8,1},{-9,1,-10}},
        {55,{-5,4,4},{-4,1,-7}},
        {75,{12,11,18},{0,1,8}},
        {86,{10,7,4},{3,1,-4.5f}},
        {90,{18,7,5},{10,1,-8}},
        {95,{7,5,4.7f},{9,1,-3.3f}},
        {100,{18,7,2},{13,3,-6}},
        {103,{18,7,2},{13,3,-6}},
        {110,{18,7,2},{13,3,-6}},
        {112,{18,8,-1},{8,1,-14}},
        {115,{14,6,-4},{8,1,-14}},
        {121,{13,5,-5},{9,1,-13}},
        {126,{8,5,-3},{8,1,-14}},
        {130,{0,14,5},{0,0,-14}},
        {136,{0,7,-4},{0,1,-15}},
        {141,{13,8,-7},{8,1,-14}},
        {145,{2,9,-3},{8,1,-14}},
        {150,{0,14,24},{0,1,-8}}
    };

    const glm::vec3 trainingRoute[] = {
        {-7.4f,0.0f,-6.80f}, // The first steps lead away from the egg and toward the paddock.
        {-8.0f,0.0f,-8.10f}, {-10.0f,0.0f,-9.70f},
        {-12.0f,0.0f,-11.40f}, {-10.0f,0.0f,-12.20f},
        {-7.2f,0.0f,-11.0f}, {-6.5f,0.0f,-9.0f}, {-7.0f,0.0f,-8.0f}
    };

    const glm::vec3 villageRoute[] = {
        {-7.0f,0.0f,-8.0f}, // Start at the training paddock after a time-skip.
        {-4.0f,0.0f,-7.0f}, {3.5f,0.0f,-6.1f}, // Approach the open gate down its center.
        { 3.5f,0.0f,-4.2f}, { 3.5f,0.0f,-2.60f},
        { 3.5f,0.0f, 2.20f}, { 3.5f,0.0f,5.00f},
        { 1.8f,0.0f, 5.00f},
        { 0.8f,0.0f, 9.00f},
        { 0.2f,0.0f,12.00f}, // Join the north end of the existing dirt road.
        { 0.4f,0.0f, 9.50f},
        { 1.0f,0.0f, 7.00f},
        { 1.4f,0.0f, 4.20f},
        { 3.5f,0.0f, 4.20f}, { 3.5f,0.0f,-5.70f},
        { 4.2f,0.0f,-7.00f}, // Dirt road terminus beside the track.
        { 6.2f,0.0f,-7.20f},
        { 8.0f,0.0f,-5.00f},
        { 9.0f,0.0f,-3.30f}  // Stop on the camera-facing side of the board.
    };
}

CinematicController::CinematicController()
    : time(0.0f),isPaused(false),cameraPosition(shots[0].camera),cameraTarget(shots[0].target) {}

void CinematicController::togglePause() { isPaused=!isPaused; }

void CinematicController::restart()
{
    time=0.0f;
    isPaused=false;
    cameraPosition=shots[0].camera;
    cameraTarget=shots[0].target;
}

int CinematicController::titleCard() const
{
    if(time<5.0f) return 0;
    if(time>=53.0f && time<58.0f) return 1;
    if(time>=74.0f && time<79.0f) return 5;
    if(time>=105.0f && time<109.0f) return 2;
    if(time>=122.0f && time<128.0f) return 3;
    if(time>=147.0f) return 4;
    return -1;
}

float CinematicController::titleOpacity() const
{
    const int card=titleCard();
    if(card<0) return 0.0f;
    float start=0.0f,end=5.0f;
    switch(card)
    {
        case 1: start=53.0f; end=58.0f; break;
        case 5: start=74.0f; end=79.0f; break;
        case 2: start=105.0f; end=109.0f; break;
        case 3: start=122.0f; end=128.0f; break;
        case 4: start=147.0f; end=149.35f; break;
        default: break;
    }
    return ease((time-start)/0.45f)*(1.0f-ease((time-(end-0.45f))/0.45f));
}

float CinematicController::brightness() const
{
    // Fade to black, hold through the hidden reposition, then reveal the starting grid.
    float transition=1.0f;
    if(time>=109.4f && time<110.0f)
        transition=1.0f-ease((time-109.4f)/0.6f);
    else if(time>=110.0f && time<112.0f)
        transition=0.0f;
    else if(time>=112.0f && time<112.6f)
        transition=ease((time-112.0f)/0.6f);
    const float finalFade=1.0f-ease((time-149.0f)/1.0f);
    return transition*finalFade;
}

void CinematicController::update(float deltaTime,VillageScene& scene,Camera& camera)
{
    deltaTime=std::clamp(deltaTime,0.0f,0.05f);
    if(!isPaused)
    {
        time=std::min(Duration,time+deltaTime);
        scene.update(deltaTime);
    }
    const float t=time;

    Chicken& baby=scene.getBabyChick();
    Chicken& adult=scene.getAdultChick();
    Chicken& family=scene.getRegularChick();
    Chicken& duck=scene.getVillainDuck();

    // The egg rocks, develops visible pips, then opens before the hatchling appears.
    const float rockEnvelope=ease((t-16.0f)/5.0f)*(1.0f-ease((t-22.0f)/2.0f));
    scene.getHatchingEgg().setRockAmount(0.045f*rockEnvelope*std::sin(t*8.0f));
    scene.getHatchingEgg().setCrackProgress(ease((t-20.0f)/6.0f));
    const float shellOpening=ease((t-23.0f)/4.0f);
    scene.getHatchingEgg().setHatchProgress(shellOpening);
    const float hatch=ease((t-26.0f)/13.0f);
    const float chickReveal=ease((t-26.5f)/1.5f);
    const float trainingProgress=std::clamp((t-42.0f)/13.0f,0.0f,1.0f);
    const float routeProgress=std::clamp((t-55.0f)/40.0f,0.0f,1.0f);
    glm::vec3 bluePosition=routePoint(routeProgress,villageRoute,std::size(villageRoute));
    float blueYaw=routeYaw(routeProgress,villageRoute,std::size(villageRoute));
    if(t<39.0f)
    {
        // Keep the feet at floor height; the shell opening and forward motion reveal the chick.
        bluePosition=glm::vec3(-8.0f,0.015f+0.025f*std::sin(glm::pi<float>()*hatch),
                               -7.20f+1.10f*ease(hatch/0.72f));
        // The chick faces the opening and pushes toward the coop ramp.
        blueYaw=-glm::half_pi<float>();
    }
    else if(t<42.0f)
    {
        const glm::vec3 eggExit(-8.0f,0.0f,-6.10f);
        bluePosition=mix(eggExit,trainingRoute[0],(t-39.0f)/3.0f);
        blueYaw=routeYaw(0.0f,trainingRoute,std::size(trainingRoute));
    }
    else if(t<55.0f)
    {
        bluePosition=routePoint(trainingProgress,trainingRoute,std::size(trainingRoute));
        blueYaw=routeYaw(trainingProgress,trainingRoute,std::size(trainingRoute));
    }

    // Keep one blue bird model through hatching, growth and the race so it never vanishes in a model swap.
    const float grownSize=0.55f+0.30f*ease((t-35.0f)/26.0f);
    baby.setPosition(bluePosition);
    baby.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    baby.setScale(glm::vec3(0.0f)); // The adult mesh below carries the same bird continuously.

    adult.setPosition(bluePosition);
    adult.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    adult.setScale(glm::vec3(grownSize*chickReveal));
    adult.setHatchPose(hatch);
    adult.setAnimation(t<26.0f ? ChickenAnimation::Idle :
                       (t<39.0f ? ChickenAnimation::Hatching :
                       (t<95.0f ? ChickenAnimation::Walking : ChickenAnimation::Idle)));
    adult.setLocomotionSpeed(1.5f);
    if(t>=42.0f && t<55.0f)
        adult.setLocomotionSpeed(routeLength(trainingRoute,std::size(trainingRoute))/13.0f);
    else if(t>=55.0f && t<95.0f)
        adult.setLocomotionSpeed(routeLength(villageRoute,std::size(villageRoute))/40.0f);

    // The mother follows a clear path to the nest, watches the hatch, then escorts the chick.
    const glm::vec3 motherToNest[]={{-10.5f,0,-4.5f},{-10.5f,0,-6.2f},{-10.0f,0,-7.45f}};
    const glm::vec3 motherPaddock[]={{-10.0f,0,-7.45f},{-11.6f,0,-8.6f},{-12.0f,0,-10.1f},
        {-10.5f,0,-11.4f},{-8.8f,0,-10.0f},{-8.2f,0,-8.0f}};
    const glm::vec3 motherReturn[]={{-8.2f,0,-8.0f},{-11.8f,0,-8.0f},{-12.0f,0,-5.4f},
        {-10.5f,0,-4.5f}};
    float motherYaw=glm::radians(-6.0f);
    if(t<18.0f) family.setPosition(glm::vec3(-10.5f,0.0f,-4.5f));
    else if(t<26.0f)
    {
        const float p=(t-18.0f)/8.0f;
        family.setPosition(routePoint(p,motherToNest,std::size(motherToNest)));
        motherYaw=routeYaw(p,motherToNest,std::size(motherToNest));
    }
    else if(t<39.0f) family.setPosition(motherToNest[2]);
    else if(t<54.0f)
    {
        const float p=(t-39.0f)/15.0f;
        family.setPosition(routePoint(p,motherPaddock,std::size(motherPaddock)));
        motherYaw=routeYaw(p,motherPaddock,std::size(motherPaddock));
    }
    else if(t<78.0f)
    {
        const float p=(t-54.0f)/24.0f;
        family.setPosition(routePoint(p,motherReturn,std::size(motherReturn)));
        motherYaw=routeYaw(p,motherReturn,std::size(motherReturn));
    }
    else family.setPosition(glm::vec3(-10.5f,0.0f,-4.5f));
    family.setRotation(glm::vec3(0.0f,motherYaw,0.0f));
    family.setAnimation((t>=18.0f && t<26.0f) || (t>=39.0f && t<78.0f)
        ? ChickenAnimation::Walking : ((t>=26.0f && t<39.0f) ? ChickenAnimation::Watching : ChickenAnimation::Idle));
    family.setLocomotionSpeed(1.5f);
    if(t>=18.0f && t<26.0f)
        family.setLocomotionSpeed(routeLength(motherToNest,std::size(motherToNest))/8.0f);
    else if(t>=39.0f && t<54.0f)
        family.setLocomotionSpeed(routeLength(motherPaddock,std::size(motherPaddock))/15.0f);
    else if(t>=54.0f && t<78.0f)
        family.setLocomotionSpeed(routeLength(motherReturn,std::size(motherReturn))/24.0f);

    // The visiting duck crosses through the central gate, then follows the road around the sign.
    // Keep the visiting duck full-sized off camera, then walk it through the open gate.
    // The northbound segment at x=3.5 is the clear 2.3 m opening in the fence.
    const glm::vec3 duckArrival[]={{-45.0f,0.0f,-10.0f},{-30.0f,0.0f,-10.0f},
        {-16.0f,0.0f,-10.0f},{-7.0f,0.0f,-10.0f},{3.5f,0.0f,-10.0f},
        {3.5f,0.0f,-6.0f},{3.5f,0.0f,-4.2f},{7.0f,0.0f,-3.3f},
        {18.5f,0.0f,-3.3f},{18.5f,0.0f,-4.5f}};
    duck.setScale(glm::vec3(0.85f));
    duck.setLocomotionSpeed(routeLength(duckArrival,std::size(duckArrival))/35.0f);
    if(t<60.0f)
    {
        duck.setPosition(duckArrival[0]);
        duck.setAnimation(ChickenAnimation::Idle);
    }
    else if(t<95.0f)
    {
        const float approach=std::clamp((t-60.0f)/35.0f,0.0f,1.0f);
        duck.setPosition(routePoint(approach,duckArrival,std::size(duckArrival)));
        duck.setRotation(glm::vec3(0.0f,routeYaw(approach,duckArrival,std::size(duckArrival)),0.0f));
        duck.setAnimation(ChickenAnimation::Walking);
    }
    else
    {
        duck.setPosition(duckArrival[std::size(duckArrival)-1]);
        duck.setRotation(glm::vec3(0.0f,2.88f,0.0f)); // Turn toward the championship sign.
        duck.setAnimation(ChickenAnimation::Idle);
    }

    // Restore grass contact for the village act; race staging overrides this to track height.
    adult.setGroundHeight(-0.045f);
    duck.setGroundHeight(-0.045f);

    if(t>=95.0f && t<115.0f)
    {
        // Stop in front of the sign and face it instead of walking through its frame.
        adult.setPosition(villageRoute[std::size(villageRoute)-1]);
        adult.setRotation(glm::vec3(0.0f,0.59f,0.0f));
        adult.setAnimation(ChickenAnimation::Idle);
    }
    else if(t>=110.0f && t<130.0f)
    {
        // Walk around the sign to the two separate lanes instead of teleporting.
        const glm::vec3 blueStartRoute[]={{9.0f,0.0f,-3.3f},{7.4f,0.0f,-3.3f},
            {7.3f,0.0f,-6.8f},{7.3f,0.0f,-9.8f},{8.8f,0.0f,-14.8f},{8.8f,0.0f,-14.0f}};
        const glm::vec3 duckStartRoute[]={{18.5f,0.0f,-4.5f},{19.0f,0.0f,-7.0f},
            {18.0f,0.0f,-9.0f},{14.0f,0.0f,-10.0f},{10.1f,0.0f,-14.8f},{10.1f,0.0f,-14.0f}};
        const float ready=std::clamp((t-110.0f)/20.0f,0.0f,1.0f);
        adult.setPosition(routePoint(ready,blueStartRoute,std::size(blueStartRoute)));
        duck.setPosition(routePoint(ready,duckStartRoute,std::size(duckStartRoute)));
        adult.setRotation(glm::vec3(0.0f,routeYaw(ready,blueStartRoute,std::size(blueStartRoute)),0.0f));
        duck.setRotation(glm::vec3(0.0f,routeYaw(ready,duckStartRoute,std::size(duckStartRoute)),0.0f));
        adult.setGroundHeight(-0.025f);
        duck.setGroundHeight(-0.025f);
        adult.setLocomotionSpeed(routeLength(blueStartRoute,std::size(blueStartRoute))/20.0f);
        duck.setLocomotionSpeed(routeLength(duckStartRoute,std::size(duckStartRoute))/20.0f);
        const ChickenAnimation approach=ready<1.0f ? ChickenAnimation::Walking : ChickenAnimation::Idle;
        adult.setAnimation(approach);
        duck.setAnimation(approach);
    }
    else if(t>=130.0f)
    {
        // Separate lap lengths give the inside-lane chicken a real lead, not a stalled duck.
        adult.setGroundHeight(-0.025f);
        duck.setGroundHeight(-0.025f);
        const float blueRadiusX=8.8f,blueRadiusZ=4.6f;
        const float duckRadiusX=10.1f,duckRadiusZ=5.7f;
        constexpr float blueLapSeconds=12.5f;
        constexpr float duckLapSeconds=15.0f;
        const float raceTime=t-130.0f;
        const glm::vec3 winnerRunOff[]={{8.8f,0.0f,-14.0f},{8.5f,0.0f,-12.7f},
            {7.2f,0.0f,-12.0f},{6.4f,0.0f,-12.0f}};
        const glm::vec3 duckRunOff[]={{10.1f,0.0f,-14.0f},{10.7f,0.0f,-12.8f},
            {12.0f,0.0f,-12.1f},{12.3f,0.0f,-12.1f}};

        if(raceTime<blueLapSeconds)
        {
            const float lap=raceTime/blueLapSeconds;
            const float angle=lap*glm::two_pi<float>();
            const float angularSpeed=glm::two_pi<float>()/blueLapSeconds;
            adult.setLocomotionSpeed(std::sqrt(std::pow(blueRadiusX*std::sin(angle)*angularSpeed,2.0f)
                                               +std::pow(blueRadiusZ*std::cos(angle)*angularSpeed,2.0f)));
            adult.setPosition(glm::vec3(blueRadiusX*std::cos(angle),0.0f,-14.0f+blueRadiusZ*std::sin(angle)));
            const float yaw=std::atan2(-blueRadiusZ*std::cos(angle),-blueRadiusX*std::sin(angle));
            adult.setRotation(glm::vec3(0.0f,yaw,0.0f));
            adult.setAnimation(ChickenAnimation::Running);
        }
        else if(raceTime<blueLapSeconds+1.5f)
        {
            const float exitProgress=(raceTime-blueLapSeconds)/1.5f;
            adult.setLocomotionSpeed(routeLength(winnerRunOff,std::size(winnerRunOff))/1.5f);
            adult.setPosition(routePoint(exitProgress,winnerRunOff,std::size(winnerRunOff)));
            adult.setRotation(glm::vec3(0.0f,routeYaw(exitProgress,winnerRunOff,std::size(winnerRunOff)),0.0f));
            adult.setAnimation(ChickenAnimation::Running);
        }
        else
        {
            // The winner clears the lane before hopping and flapping in the infield.
            adult.setPosition(winnerRunOff[std::size(winnerRunOff)-1]);
            adult.setRotation(glm::vec3(0.0f,-2.12f,0.0f));
            adult.setAnimation(ChickenAnimation::Celebrating);
            family.setAnimation(ChickenAnimation::Celebrating);
        }

        if(raceTime<duckLapSeconds)
        {
            const float lap=raceTime/duckLapSeconds;
            const float angle=lap*glm::two_pi<float>();
            const float angularSpeed=glm::two_pi<float>()/duckLapSeconds;
            duck.setLocomotionSpeed(std::sqrt(std::pow(duckRadiusX*std::sin(angle)*angularSpeed,2.0f)
                                              +std::pow(duckRadiusZ*std::cos(angle)*angularSpeed,2.0f)));
            duck.setPosition(glm::vec3(duckRadiusX*std::cos(angle),0.0f,-14.0f+duckRadiusZ*std::sin(angle)));
            const float yaw=std::atan2(-duckRadiusZ*std::cos(angle),-duckRadiusX*std::sin(angle));
            duck.setRotation(glm::vec3(0.0f,yaw,0.0f));
            duck.setAnimation(ChickenAnimation::Running);
        }
        else if(raceTime<duckLapSeconds+1.5f)
        {
            // Cross the finish first, then step beyond the outer lane and droop the wings.
            const float exitProgress=(raceTime-duckLapSeconds)/1.5f;
            duck.setLocomotionSpeed(routeLength(duckRunOff,std::size(duckRunOff))/1.5f);
            duck.setPosition(routePoint(exitProgress,duckRunOff,std::size(duckRunOff)));
            duck.setRotation(glm::vec3(0.0f,routeYaw(exitProgress,duckRunOff,std::size(duckRunOff)),0.0f));
            duck.setAnimation(ChickenAnimation::Disappointed);
        }
        else
        {
            duck.setPosition(duckRunOff[std::size(duckRunOff)-1]);
            duck.setRotation(glm::vec3(0.0f,-2.12f,0.0f));
            duck.setAnimation(ChickenAnimation::Disappointed);
        }
    }

    resolveAllCollisions(baby,adult,family,duck);

    int index=0;
    while(index+2<static_cast<int>(std::size(shots)) && t>=shots[index+1].time) ++index;
    const Shot& a=shots[index];
    const Shot& b=shots[index+1];
    const float portion=(t-a.time)/(b.time-a.time);
    cameraPosition=mix(a.camera,b.camera,portion);
    cameraTarget=mix(a.target,b.target,portion);

    // Follow the same continuous path through the first steps, growth and approach.
    if(t>=35.0f && t<55.0f)
    {
        cameraTarget=baby.getPosition()+glm::vec3(0,0.8f,0);
        cameraPosition=baby.getPosition()+glm::vec3(-2.5f,3.5f,-5.5f);
    }
    else if(t>=55.0f && t<75.0f)
    {
        cameraTarget=adult.getPosition()+glm::vec3(0,0.9f,0);
        cameraPosition=adult.getPosition()+glm::vec3(-2.5f,4.5f,-7.5f);
    }
    else if(t>=112.0f && t<130.0f)
    {
        // Keep both racers in frame while they walk from the board to their lanes.
        const glm::vec3 midpoint=(adult.getPosition()+duck.getPosition())*0.5f;
        const glm::vec3 trackingCamera=midpoint+glm::vec3(10.0f,7.0f,12.0f);
        const glm::vec3 trackingTarget=midpoint+glm::vec3(0.0f,0.9f,0.0f);
        if(t<129.0f)
        {
            cameraPosition=trackingCamera;
            cameraTarget=trackingTarget;
        }
        else
        {
            const float settle=ease(t-129.0f);
            cameraPosition=mix(trackingCamera,cameraPosition,settle);
            cameraTarget=mix(trackingTarget,cameraTarget,settle);
        }
    }
    camera.setPose(cameraPosition,cameraTarget);
}
