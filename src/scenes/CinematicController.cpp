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
        // Cover the torso, tail and the front beak so body-to-body separation is conservative.
        // Include the forward beak and back tail in the ground-plane body envelope.
        return 0.84f*std::max(scale.x,std::max(scale.y,scale.z));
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
        // The baby and adult are alternate ages of one character, never separate obstacles.
        const bool babyActive=baby.getOpacity()>0.001f;
        const bool adultActive=adult.getOpacity()>0.001f;
        const bool familyActive=family.getOpacity()>0.001f;
        const bool duckActive=duck.getOpacity()>0.001f;

        Chicken* birds[]={&baby,&adult,&family,&duck};

        // Alternate wall and pair constraints so animals cannot overlap after a wall correction.
        for(int pass=0;pass<12;++pass)
        {
            if(babyActive) resolveWorldCollisions(baby);
            if(adultActive) resolveWorldCollisions(adult);
            if(familyActive) resolveWorldCollisions(family);
            if(duckActive) resolveWorldCollisions(duck);
            const bool active[]={babyActive,adultActive,familyActive,duckActive};
            for(int i=0;i<4;++i) for(int j=i+1;j<4;++j)
            {
                // Baby and adult are two age models of one bird, never two colliders.
                if(i<2 && j<2) continue;
                if(active[i] && active[j]) separate(*birds[i],*birds[j]);
            }
        }
        // Leave the final constraint as a pair solve, so a wall clamp cannot reintroduce overlap.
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
        {-8.0f,0.0f,-9.15f}, // Continue straight out of the egg before turning into the paddock.
        {-8.0f,0.0f,-10.45f}, {-9.6f,0.0f,-11.50f},
        {-11.8f,0.0f,-12.20f}, {-9.4f,0.0f,-12.70f},
        {-7.0f,0.0f,-11.20f}, {-6.4f,0.0f,-9.50f}, {-7.0f,0.0f,-8.0f}
    };

    const glm::vec3 villageRoute[] = {
        {-7.0f,0.0f,-8.0f}, // Continue from the final training loop after a time-skip.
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
    if(time>=51.0f && time<55.0f) return 1;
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
        case 1: start=51.0f; end=55.0f; break;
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
    // The black age cut conceals the baby/adult model change; a second cut hides race staging.
    float ageCut=1.0f;
    if(time>=55.0f && time<55.4f) ageCut=1.0f-ease((time-55.0f)/0.4f);
    else if(time>=55.4f && time<55.65f) ageCut=0.0f;
    else if(time>=55.65f && time<56.05f) ageCut=ease((time-55.65f)/0.4f);

    float raceCut=1.0f;
    if(time>=109.4f && time<110.0f)
        raceCut=1.0f-ease((time-109.4f)/0.6f);
    else if(time>=110.0f && time<112.0f)
        raceCut=0.0f;
    else if(time>=112.0f && time<112.6f)
        raceCut=ease((time-112.0f)/0.6f);
    const float finalFade=1.0f-ease((time-149.0f)/1.0f);
    return ageCut*raceCut*finalFade;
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
    // The cracked egg rolls onto its side before the chick pushes through the broad opening.
    scene.getHatchingEgg().setRollAngle(-glm::half_pi<float>()*ease((t-20.0f)/5.0f));
    const float shellOpening=ease((t-23.0f)/4.0f);
    scene.getHatchingEgg().setHatchProgress(shellOpening);
    const float hatch=ease((t-27.0f)/12.0f);
    const float chickReveal=ease((t-27.0f)/1.4f);
    const float trainingPhase=std::clamp((t-42.0f)/13.0f,0.0f,1.0f);
    const float trainingProgress=ease(trainingPhase);
    const float villagePhase=std::clamp((t-55.0f)/40.0f,0.0f,1.0f);
    const float routeProgress=ease(villagePhase);
    glm::vec3 bluePosition=routePoint(routeProgress,villageRoute,std::size(villageRoute));
    float blueYaw=routeYaw(routeProgress,villageRoute,std::size(villageRoute));
    if(t<34.0f)
    {
        // The chick appears only after the cap opens, then pushes through the exposed end.
        const float eggExitProgress=ease((t-27.0f)/7.0f);
        // Keep the torso clear of the lower shell rim from its first visible frame.
        bluePosition=glm::vec3(-8.0f,0.0f,-7.50f-0.78f*eggExitProgress);
        blueYaw=glm::half_pi<float>();
    }
    else if(t<42.0f)
    {
        const glm::vec3 eggExit(-8.0f,0.0f,-8.28f);
        // Carry the hatchling away from the shell before beginning its paddock loop.
        bluePosition=eggExit+(trainingRoute[0]-eggExit)*std::clamp((t-34.0f)/8.0f,0.0f,1.0f);
        blueYaw=routeYaw(0.0f,trainingRoute,std::size(trainingRoute));
    }
    else if(t<55.0f)
    {
        bluePosition=routePoint(trainingProgress,trainingRoute,std::size(trainingRoute));
        blueYaw=routeYaw(trainingProgress,trainingRoute,std::size(trainingRoute));
    }

    // The chick grows visibly through its training montage; the Months Later cut marks adulthood.
    float chickSize=0.30f+0.12f*ease((t-26.5f)/12.5f);
    if(t>=39.0f)
        chickSize=0.42f+0.23f*ease((t-39.0f)/16.0f);
    // Switch at the center of the black cut so the audience never sees two heads.
    const float adultHandoff=t>=55.5f ? 1.0f : 0.0f;
    baby.setPosition(bluePosition);
    baby.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    baby.setScale(glm::vec3(chickSize*(1.0f-adultHandoff)));
    baby.setOpacity(chickReveal*(1.0f-adultHandoff));
    baby.setHatchPose(hatch);

    adult.setPosition(bluePosition);
    adult.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    adult.setScale(glm::vec3(0.85f*adultHandoff));
    adult.setOpacity(adultHandoff);
    adult.setHatchPose(1.0f);
    const ChickenAnimation blueAnimation=t<26.0f ? ChickenAnimation::Idle :
        (t<34.0f ? ChickenAnimation::Hatching :
        (t<95.0f ? ChickenAnimation::Walking : ChickenAnimation::Idle));
    adult.setAnimation(blueAnimation);
    baby.setAnimation(blueAnimation);

    // Match stride timing to each scripted segment so feet do not skate on slow moves.
    float bluePathSpeed=0.0f;
    if(t>=27.0f && t<34.0f)
    {
        const float exitPhase=std::clamp((t-27.0f)/7.0f,0.0f,1.0f);
        bluePathSpeed=0.78f*1.5f*exitPhase*(1.0f-exitPhase)/7.0f;
    }
    else if(t>=34.0f && t<42.0f)
        bluePathSpeed=glm::length(trainingRoute[0]-glm::vec3(-8.0f,0.0f,-8.28f))/8.0f;
    else if(t>=42.0f && t<55.0f)
        bluePathSpeed=routeLength(trainingRoute,std::size(trainingRoute))*6.0f*trainingPhase*(1.0f-trainingPhase)/13.0f;
    else if(t>=55.0f && t<95.0f)
        bluePathSpeed=routeLength(villageRoute,std::size(villageRoute))*6.0f*villagePhase*(1.0f-villagePhase)/40.0f;
    adult.setLocomotionSpeed(bluePathSpeed);
    baby.setLocomotionSpeed(bluePathSpeed);

    // The mother follows a clear path to the nest, watches the hatch, then escorts the chick.
    const glm::vec3 motherToNest[]={{-10.5f,0,-4.5f},{-10.5f,0,-6.2f},{-10.0f,0,-7.45f}};
    // Keep the mother outside the chick's training loop so their paths never cross.
    const glm::vec3 motherPaddock[]={{-10.0f,0,-7.45f},{-12.4f,0,-7.2f},{-14.5f,0,-8.4f},
        {-14.5f,0,-10.5f}};
    const glm::vec3 motherReturn[]={{-14.5f,0,-10.5f},{-14.5f,0,-7.0f},{-12.0f,0,-5.4f},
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
        {3.5f,0.0f,-6.0f},{3.5f,0.0f,-4.2f},{3.5f,0.0f,2.2f},
        {7.0f,0.0f,2.2f},{18.5f,0.0f,2.2f},{18.5f,0.0f,-4.5f}};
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
            {7.3f,0.0f,-6.8f},{7.3f,0.0f,-9.8f},{8.6f,0.0f,-14.8f},{8.6f,0.0f,-14.0f}};
        const glm::vec3 duckStartRoute[]={{18.5f,0.0f,-4.5f},{19.0f,0.0f,-7.0f},
            {18.0f,0.0f,-9.0f},{14.0f,0.0f,-10.0f},{10.1f,0.0f,-14.8f},{10.1f,0.0f,-14.0f}};
        const float ready=std::clamp((t-110.0f)/20.0f,0.0f,1.0f);
        adult.setPosition(routePoint(ready,blueStartRoute,std::size(blueStartRoute)));
        duck.setPosition(routePoint(ready,duckStartRoute,std::size(duckStartRoute)));
        adult.setRotation(glm::vec3(0.0f,routeYaw(ready,blueStartRoute,std::size(blueStartRoute)),0.0f));
        duck.setRotation(glm::vec3(0.0f,routeYaw(ready,duckStartRoute,std::size(duckStartRoute)),0.0f));
        adult.setGroundHeight(-0.035f);
        duck.setGroundHeight(-0.035f);
        adult.setLocomotionSpeed(routeLength(blueStartRoute,std::size(blueStartRoute))/20.0f);
        duck.setLocomotionSpeed(routeLength(duckStartRoute,std::size(duckStartRoute))/20.0f);
        const ChickenAnimation approach=ready<1.0f ? ChickenAnimation::Walking : ChickenAnimation::Idle;
        adult.setAnimation(approach);
        duck.setAnimation(approach);
    }
    else if(t>=130.0f)
    {
        // Separate lap lengths give the inside-lane chicken a real lead, not a stalled duck.
        adult.setGroundHeight(-0.035f);
        duck.setGroundHeight(-0.035f);
        // Both lanes are nested by the same 1.3 m offset, leaving room at every turn.
        const float blueRadiusX=8.6f,blueRadiusZ=4.2f;
        const float duckRadiusX=10.1f,duckRadiusZ=5.7f;
        constexpr float blueLapSeconds=12.5f;
        constexpr float duckLapSeconds=15.0f;
        const float raceTime=t-130.0f;
        const glm::vec3 winnerRunOff[]={{8.6f,0.0f,-14.0f},{8.6f,0.0f,-12.8f},
            {8.8f,0.0f,-11.4f},{7.4f,0.0f,-11.2f}};
        const glm::vec3 duckRunOff[]={{10.1f,0.0f,-14.0f},{10.1f,0.0f,-13.2f},
            {12.2f,0.0f,-13.2f},{12.2f,0.0f,-12.8f},{12.3f,0.0f,-11.4f}};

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
            // Keep a real walking gait while the duck clears the finish lane.
            const float exitProgress=(raceTime-duckLapSeconds)/1.5f;
            duck.setLocomotionSpeed(routeLength(duckRunOff,std::size(duckRunOff))/1.5f);
            duck.setPosition(routePoint(exitProgress,duckRunOff,std::size(duckRunOff)));
            duck.setRotation(glm::vec3(0.0f,routeYaw(exitProgress,duckRunOff,std::size(duckRunOff)),0.0f));
            duck.setAnimation(ChickenAnimation::Walking);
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

    // Keep the hatch and size change close enough in frame to read as one character's growth.
    if(t>=35.0f && t<75.0f)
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
