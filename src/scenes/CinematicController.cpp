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
        keepOutsideBox(bird,-6.22f,2.35f,-5.08f,-4.78f);
        keepOutsideBox(bird,4.65f,6.22f,-5.08f,-4.78f);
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
        {90,{25,6,3},{18,1,-6}},
        {95,{7,5,4.7f},{9,1,-3.3f}},
        {100,{18,7,2},{13,3,-6}},
        {103,{18,7,2},{13,3,-6}},
        {110,{18,7,2},{13,3,-6}},
        {115,{12,5,5},{7,1,-9}},
        {121,{13,5,-5},{9,1,-13}},
        {126,{8,5,-3},{8,1,-14}},
        {130,{0,14,5},{0,0,-14}},
        {136,{0,7,-4},{0,1,-15}},
        {141,{13,8,-7},{8,1,-14}},
        {145,{2,9,-3},{8,1,-14}},
        {150,{0,14,24},{0,1,-8}}
    };

    const glm::vec3 trainingRoute[] = {
        {-8.0f,0.0f,-6.10f}, // Step out into the clear paddock south of the coop.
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
    if(time>=111.0f && time<115.0f) return 2;
    if(time>=122.0f && time<128.0f) return 3;
    if(time>=145.0f) return 4;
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
        case 2: start=111.0f; end=115.0f; break;
        case 3: start=122.0f; end=128.0f; break;
        case 4: start=145.0f; end=149.35f; break;
        default: break;
    }
    return ease((time-start)/0.45f)*(1.0f-ease((time-(end-0.45f))/0.45f));
}

float CinematicController::brightness() const
{
    return 1.0f-ease((time-149.0f)/1.0f);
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

    // Open the shell, then let both halves settle into the nest and disappear.
    const float shellOpening=ease((t-22.0f)/4.0f);
    const float shellSettle=std::clamp((t-26.0f)/8.0f,0.0f,1.0f);
    scene.getHatchingEgg().setHatchProgress(shellOpening<1.0f ? shellOpening : 1.0f+shellSettle);
    const float hatch=ease((t-28.0f)/6.0f);
    const float trainingProgress=std::clamp((t-35.0f)/20.0f,0.0f,1.0f);
    const float routeProgress=std::clamp((t-55.0f)/40.0f,0.0f,1.0f);
    glm::vec3 bluePosition=routePoint(routeProgress,villageRoute,std::size(villageRoute));
    float blueYaw=routeYaw(routeProgress,villageRoute,std::size(villageRoute));
    if(t<35.0f)
    {
        bluePosition=glm::vec3(-8.0f,0.85f*(1.0f-hatch)+0.35f*std::sin(glm::pi<float>()*hatch),
                               -7.20f+1.10f*hatch);
        blueYaw=routeYaw(0.0f,trainingRoute,std::size(trainingRoute));
    }
    else if(t<55.0f)
    {
        bluePosition=routePoint(trainingProgress,trainingRoute,std::size(trainingRoute));
        blueYaw=routeYaw(trainingProgress,trainingRoute,std::size(trainingRoute));
    }

    // Crossfade the two available blue models at the same world-space path point.
    const float transition=ease((t-55.0f)/4.0f);
    const float juvenileSize=0.55f+0.12f*ease((t-35.0f)/18.0f);
    const float juvenileFade=1.0f-ease((t-51.0f)/4.0f);
    baby.setPosition(bluePosition);
    baby.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    baby.setScale(glm::vec3(juvenileSize*hatch*juvenileFade));
    baby.setAnimation(t<29.0f ? ChickenAnimation::Idle : ChickenAnimation::Running);

    adult.setPosition(bluePosition);
    adult.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    adult.setScale(glm::vec3(0.85f*transition));
    adult.setAnimation(t<61.0f ? ChickenAnimation::Walking :
                       (t<92.0f ? ChickenAnimation::Running : ChickenAnimation::Idle));

    // Place the family nearby for the respect/celebration beats, away from the route.
    const glm::vec3 familyArrival[]={{-10.5f,0,-4.5f},{-10.5f,0,-7.0f},{-7.5f,0,-8.0f},
        {-2.0f,0,-7.0f},{3.5f,0,-6.1f},{3.5f,0,-4.2f},{4.5f,0,-3.5f},{7.0f,0,-3.3f}};
    if(t<78.0f) family.setPosition(glm::vec3(-10.5f,0.0f,-4.5f));
    else if(t<94.0f) family.setPosition(routePoint((t-78.0f)/16.0f,familyArrival,std::size(familyArrival)));
    else family.setPosition(glm::vec3(7.0f,0.0f,-3.3f));
    family.setAnimation(t>=78.0f && t<94.0f ? ChickenAnimation::Walking : ChickenAnimation::Idle);

    const glm::vec3 duckArrival[]={{20.0f,0.0f,-10.0f},{19.4f,0.0f,-8.5f},
        {18.5f,0.0f,-7.0f},{18.5f,0.0f,-4.5f}};
    if(t<86.0f)
    {
        duck.setPosition(duckArrival[0]);
        duck.setScale(glm::vec3(0.0f));
        duck.setAnimation(ChickenAnimation::Idle);
    }
    else if(t<95.0f)
    {
        const float approach=std::clamp((t-86.0f)/9.0f,0.0f,1.0f);
        duck.setPosition(routePoint(approach,duckArrival,std::size(duckArrival)));
        duck.setScale(glm::vec3(0.85f*ease((t-86.0f)/2.0f)));
        duck.setAnimation(ChickenAnimation::Walking);
    }
    else
    {
        duck.setScale(glm::vec3(0.85f));
        duck.setAnimation(ChickenAnimation::Idle);
    }

    if(t>=95.0f && t<115.0f)
    {
        // Stop in front of the sign and face it instead of walking through its frame.
        adult.setPosition(villageRoute[std::size(villageRoute)-1]);
        adult.setRotation(glm::vec3(0.0f,0.59f,0.0f));
        adult.setAnimation(ChickenAnimation::Idle);
    }
    else if(t>=115.0f && t<130.0f)
    {
        const float ready=ease((t-115.0f)/10.0f);
        // The blue bird goes around the board's west end; the duck goes around its east end.
        const glm::vec3 blueStartRoute[]={{9.0f,0.0f,-3.3f},{7.5f,0.0f,-3.3f},
            {7.45f,0.0f,-6.8f},{7.5f,0.0f,-9.0f},{8.8f,0.0f,-14.0f}};
        const glm::vec3 duckStart(10.1f,0.0f,-14.0f);
        const glm::vec3 duckStartRoute[]={{18.5f,0.0f,-4.5f},{19.0f,0.0f,-7.0f},
            {18.0f,0.0f,-9.0f},{14.0f,0.0f,-10.0f},{13.0f,0.0f,-12.95f},duckStart};
        const float blueReady=std::clamp((t-115.0f)/10.0f,0.0f,1.0f);
        const float duckReady=std::clamp((t-117.0f)/8.0f,0.0f,1.0f);
        adult.setPosition(routePoint(blueReady,blueStartRoute,std::size(blueStartRoute)));
        duck.setPosition(routePoint(duckReady,duckStartRoute,std::size(duckStartRoute)));
        adult.setRotation(glm::vec3(0.0f,routeYaw(blueReady,blueStartRoute,std::size(blueStartRoute)),0.0f));
        duck.setRotation(glm::vec3(0.0f,routeYaw(duckReady,duckStartRoute,std::size(duckStartRoute)),0.0f));
        adult.setAnimation(blueReady<0.8f ? ChickenAnimation::Walking : ChickenAnimation::Idle);
        duck.setAnimation(duckReady<1.0f ? ChickenAnimation::Running : ChickenAnimation::Idle);
    }
    else if(t>=130.0f)
    {
        // The duck holds the longer outer lane while blue takes the shorter inside line.
        const float lap=std::clamp((t-130.0f)/13.0f,0.0f,1.0f);
        const float blueAngle=lap*glm::two_pi<float>();
        const float duckAngle=lap*0.96f*glm::two_pi<float>();
        const float blueRadiusX=8.8f,blueRadiusZ=4.6f;
        const float duckRadiusX=10.1f,duckRadiusZ=5.7f;
        adult.setPosition(glm::vec3(blueRadiusX*std::cos(blueAngle),0.0f,-14.0f+blueRadiusZ*std::sin(blueAngle)));
        duck.setPosition(glm::vec3(duckRadiusX*std::cos(duckAngle),0.0f,-14.0f+duckRadiusZ*std::sin(duckAngle)));
        const float blueYaw=std::atan2(-blueRadiusZ*std::cos(blueAngle),-blueRadiusX*std::sin(blueAngle));
        const float duckYaw=std::atan2(-duckRadiusZ*std::cos(duckAngle),-duckRadiusX*std::sin(duckAngle));
        adult.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
        duck.setRotation(glm::vec3(0.0f,duckYaw,0.0f));
        adult.setAnimation(lap<1.0f ? ChickenAnimation::Running : ChickenAnimation::Idle);
        duck.setAnimation(lap<1.0f ? ChickenAnimation::Running : ChickenAnimation::Idle);
        family.setAnimation(t>=143.0f ? ChickenAnimation::Running : ChickenAnimation::Idle);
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
    camera.setPose(cameraPosition,cameraTarget);
}
