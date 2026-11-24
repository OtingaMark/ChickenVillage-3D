#include "scenes/CinematicController.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace
{
    static_assert(CinematicController::Duration == 150.0f, "Trailer runtime must remain exactly 150 seconds.");
    static_assert(CinematicController::TargetFrameCount == 4500, "150 seconds at 30 FPS is 4,500 frames.");

    // Authored shots use a compact 60-second story clock. This table expands each
    // act into the requested 150-second cut while preserving one absolute clock.
    // Longer holds are placed on story beats: village reveal, hatch, growth, route,
    // championship approach, race, and the final 15-second victory sequence.
    // Piecewise-linear timing stretches authored beats without adding blank footage.
    float storyTimeAt(float trailerTime)
    {
        constexpr std::array<float,10> trailer={0,15,35,55,82,95,135,145,148,150};
        constexpr std::array<float,10> story={0,7.5f,15.5f,19.6f,25.5f,30,45,51,56,60};
        const float t=std::clamp(trailerTime,0.0f,150.0f);
        for(size_t i=0;i+1<trailer.size();++i)
        {
            if(t<=trailer[i+1])
            {
                const float blend=(t-trailer[i])/(trailer[i+1]-trailer[i]);
                return story[i]+(story[i+1]-story[i])*blend;
            }
        }
        return story.back();
    }

    float ease(float value)
    {
        value=std::clamp(value,0.0f,1.0f);
        return value*value*(3.0f-2.0f*value);
    }

    // Hatchling states are timed in the story clock, not the unrelated wall timer.
    // Recovery gives the bird a rest before it tries to stand and take its first steps.
    ChickenAnimation hatchlingStateAt(float storyTime)
    {
        if(storyTime<11.6f) return ChickenAnimation::Idle;
        if(storyTime<14.6f) return ChickenAnimation::Hatching;
        if(storyTime<15.5f) return ChickenAnimation::Recovering;
        if(storyTime<16.4f) return ChickenAnimation::Wobbling;
        if(storyTime<17.4f) return ChickenAnimation::FirstSteps;
        if(storyTime<25.5f) return ChickenAnimation::Walking;
        return ChickenAnimation::Idle;
    }

    // Wetness stays high through the shell struggle, then eases down during rest.
    float hatchlingWetnessAt(float storyTime)
    {
        return 1.0f-ease((storyTime-15.3f)/2.8f);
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
        keepOutsideBox(bird,7.35f,7.62f,-14.12f,-13.88f);
        keepOutsideBox(bird,11.20f,11.47f,-14.12f,-13.88f);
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

    // Each keyframe is a cinematic beat; smoothstep easing blends both position and aim.
    const Shot shots[] = {
        {0,{23,16,27},{0,1,-5}},
        {6,{-4,7,-3},{-5,1,-1}},
        {8,{-11,4,-10},{-8,1,-7.2f}},
        {11,{-10,3,-10},{-8,1,-7.2f}},
        {13,{-10,2.7f,-10.5f},{-8,0.7f,-7.6f}},
        {16,{-12,1.5f,-12},{-8,0.4f,-9.5f}},
        {18,{-7,1.6f,-13},{-8,0.7f,-9.0f}},
        {20,{1,8,12},{0,1,0}},
        {23,{10,8,3},{13,3,-6}},
        {26,{5.75f,6.1f,4.1f},{13.75f,0.9f,-3.9f}},
        {29,{16,6,3},{8,1,-14}},
        {30,{1.35f,7,-6},{9.35f,1,-14}},
        {33,{0,14,0},{0,1,-14}},
        {37,{1,16,-1},{0,1,-14}},
        {41,{8,5,-8},{8.5f,1,-14}},
        {45,{16.7f,5,-4.4f},{9.7f,1,-11.4f}},
        {49,{-2,5,-3},{7,1,-11}},
        {53,{0,14,24},{0,1,-5}},
        {60,{0,14,24},{0,1,-5}}
    };

    const glm::vec3 chickGrowthRoute[] = {
        {-7.70f,0.0f,-8.35f}, {-9.2f,0.0f,-9.1f}, {-9.8f,0.0f,-10.3f},
        {-8.1f,0.0f,-10.9f}, {-7.0f,0.0f,-9.7f}, {-7.0f,0.0f,-8.0f}
    };

    const glm::vec3 villageRoute[] = {
        {-7.0f,0.0f,-8.0f}, // Continue from the chick's growth montage toward the championship board.
        {-4.0f,0.0f,-7.0f}, {3.5f,0.0f,-6.1f}, // Approach the open gate down its center.
        {3.5f,0.0f,-3.0f}, {6.2f,0.0f,-3.0f},
        {8.0f,0.0f,-4.5f},
        { 9.0f,0.0f,-3.30f}  // Stop on the camera-facing side of the board.
    };

    const glm::vec3 firstStepsRoute[] = {
        {-8.0f,0.0f,-8.28f}, {-7.90f,0.0f,-8.33f}, {-7.70f,0.0f,-8.35f}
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
    const float story=storyTimeAt(time);
    if(story>=56.0f) return 0;
    if(story>=51.0f && story<53.4f) return 4;
    if(story>=29.0f && story<30.0f) return 5;
    if(story>=21.0f && story<22.4f) return 2;
    if(story>=18.0f && story<19.6f) return 1;
    return -1;
}

float CinematicController::titleOpacity() const
{
    const float story=storyTimeAt(time);
    const int card=titleCard();
    if(card<0) return 0.0f;
    float start=0.0f,end=0.0f;
    switch(card)
    {
        case 0: start=56.0f; end=60.0f; break;
        case 1: start=18.0f; end=19.6f; break;
        case 2: start=21.0f; end=22.4f; break;
        case 4: start=51.0f; end=53.4f; break;
        case 5: start=29.0f; end=30.0f; break;
        default: break;
    }
    const float fade=std::min(0.35f,(end-start)*0.28f);
    return ease((story-start)/fade)*(1.0f-ease((story-(end-fade))/fade));
}

float CinematicController::brightness() const
{
    const float story=storyTimeAt(time);
    // Hide the chick-to-adult model cut briefly, then fade out after the end title.
    float ageCut=1.0f;
    if(story>=18.8f && story<19.05f) ageCut=1.0f-ease((story-18.8f)/0.25f);
    else if(story>=19.05f && story<19.35f) ageCut=0.0f;
    else if(story>=19.35f && story<19.6f) ageCut=ease((story-19.35f)/0.25f);
    return ageCut*(1.0f-ease((story-59.0f)/1.0f));
}

void CinematicController::update(float deltaTime,VillageScene& scene,Camera& camera)
{
    // Keep the master clock tied to real elapsed time; only per-character integration
    // clamps large simulation steps, so low frame rates cannot stretch a 150s trailer.
    deltaTime=std::max(deltaTime,0.0f);
    const float previousStoryTime=storyTimeAt(time);
    if(!isPaused)
        time=std::min(Duration,time+deltaTime);
    const float t=storyTimeAt(time);
    // Character animation and environment reveals consume the same mapped story delta.
    scene.update(std::clamp(t-previousStoryTime,0.0f,0.05f));

    Chicken& baby=scene.getBabyChick();
    Chicken& adult=scene.getAdultChick();
    Chicken& family=scene.getRegularChick();
    Chicken& duck=scene.getVillainDuck();

    // Scene 1 stays village-only; the nest begins its hatch sequence after the establishing shots.
    // Keep the shell through the hatch, then clear it once the chick has settled
    // beside the nest. The nest itself remains as a village prop.
    scene.getHatchingEgg().setVisible(t < 16.4f);
    const float rock=ease((t-8.3f)/1.2f)*(1.0f-ease((t-12.0f)/0.5f));
    scene.getHatchingEgg().setRockAmount(0.045f*rock*std::sin(t*8.0f));
    scene.getHatchingEgg().setCrackProgress(ease((t-9.1f)/2.0f));
    scene.getHatchingEgg().setRollAngle(-glm::half_pi<float>()*ease((t-9.8f)/1.7f));
    scene.getHatchingEgg().setHatchProgress(ease((t-10.0f)/1.5f));

    const float hatch=ease((t-8.3f)/6.4f);
    const glm::vec3 eggCenter(-8.0f,0.58f,-7.20f);
    const glm::vec3 eggExit(-8.0f,0.0f,-8.28f);
    glm::vec3 bluePosition=eggCenter;
    float blueYaw=glm::half_pi<float>();

    const float firstStepPhase=std::clamp((t-16.4f)/1.0f,0.0f,1.0f);
    const float firstStepProgress=ease(firstStepPhase);
    const float growthPhase=std::clamp((t-17.4f)/2.2f,0.0f,1.0f);
    const float growthProgress=ease(growthPhase);
    if(t<15.5f)
    {
        // The same chick remains inside the shell until the upper opening is wide;
        // its continuous path then lowers its feet onto the ground beside the nest.
        const float exit=ease((t-11.5f)/4.0f);
        bluePosition=eggCenter+(eggExit-eggCenter)*exit;
    }
    else if(t<19.6f)
    {
        // Rest beside the nest first, then take hesitant short steps before the wider loop.
        if(t<16.4f) bluePosition=eggExit;
        else if(t<17.4f)
        {
            bluePosition=routePoint(firstStepProgress,firstStepsRoute,std::size(firstStepsRoute));
            blueYaw=routeYaw(firstStepProgress,firstStepsRoute,std::size(firstStepsRoute));
        }
        else
        {
            bluePosition=routePoint(growthProgress,chickGrowthRoute,std::size(chickGrowthRoute));
            blueYaw=routeYaw(growthProgress,chickGrowthRoute,std::size(chickGrowthRoute));
        }
    }
    else if(t<25.5f)
    {
        const float progress=ease((t-19.6f)/5.9f);
        bluePosition=routePoint(progress,villageRoute,std::size(villageRoute));
        blueYaw=routeYaw(progress,villageRoute,std::size(villageRoute));
    }
    else
    {
        bluePosition=villageRoute[std::size(villageRoute)-1];
        blueYaw=0.59f; // Face the board from its clear viewing side.
    }

    // The time-skip is concealed by the black transition between 18.8 and 19.6 seconds.
    const float adultHandoff=t>=19.35f ? 1.0f : 0.0f;
    const float chickSize=0.30f+0.30f*ease((t-11.8f)/6.8f);
    baby.setPosition(bluePosition);
    baby.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    baby.setScale(glm::vec3(chickSize));
    // The chick object exists at the egg from frame one; the intact shell occludes it.
    baby.setOpacity(1.0f-adultHandoff);
    baby.setHatchPose(hatch);
    baby.setFeatherWetness(hatchlingWetnessAt(t));

    adult.setPosition(bluePosition);
    adult.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
    adult.setScale(glm::vec3(0.85f));
    adult.setOpacity(adultHandoff);
    adult.setHatchPose(1.0f);

    const ChickenAnimation blueAnimation=hatchlingStateAt(t);
    baby.setAnimation(blueAnimation);
    adult.setAnimation(blueAnimation);

    // Derivatives of the eased route phase set foot cadence to match world travel speed.
    float blueSpeed=0.0f;
    if(t>=11.6f && t<15.5f)
    {
        const float p=std::clamp((t-11.5f)/4.0f,0.0f,1.0f);
        // Smoothstep derivative is 6p(1-p); use it so foot cadence matches route speed.
        blueSpeed=glm::length(eggExit-eggCenter)*6.0f*p*(1.0f-p)/4.0f;
    }
    else if(t>=16.4f && t<17.4f)
        blueSpeed=routeLength(firstStepsRoute,std::size(firstStepsRoute))*6.0f*firstStepPhase*(1.0f-firstStepPhase);
    else if(t>=17.4f && t<19.6f)
        blueSpeed=routeLength(chickGrowthRoute,std::size(chickGrowthRoute))*6.0f*growthPhase*(1.0f-growthPhase)/2.2f;
    else if(t>=19.6f && t<25.5f)
    {
        const float p=std::clamp((t-19.6f)/5.9f,0.0f,1.0f);
        blueSpeed=routeLength(villageRoute,std::size(villageRoute))*6.0f*p*(1.0f-p)/5.9f;
    }
    adult.setLocomotionSpeed(blueSpeed);
    baby.setLocomotionSpeed(blueSpeed);
    adult.setGroundHeight(-0.045f);
    adult.setFeatherWetness(0.0f);
    baby.setGroundHeight(-0.045f);

    // The family hen walks to the nest, watches the hatch, then returns without crossing the chick.
    const glm::vec3 henToNest[]={{-10.5f,0,-4.5f},{-10.5f,0,-6.2f},{-10.0f,0,-7.45f}};
    const glm::vec3 henReturn[]={{-10.0f,0,-7.45f},{-10.5f,0,-6.2f},{-10.5f,0,-4.5f}};
    const glm::vec3 henToFans[]={{-10.5f,0,-4.5f},{-12.0f,0,-8.0f},{-13.2f,0,-11.0f}};
    float henYaw=glm::radians(-6.0f);
    if(t<8.0f) family.setPosition(henToNest[0]);
    else if(t<11.0f)
    {
        const float p=ease((t-8.0f)/3.0f);
        family.setPosition(routePoint(p,henToNest,std::size(henToNest)));
        henYaw=routeYaw(p,henToNest,std::size(henToNest));
    }
    else if(t<15.5f) family.setPosition(henToNest[2]);
    else if(t<18.0f)
    {
        const float p=ease((t-15.5f)/2.5f);
        family.setPosition(routePoint(p,henReturn,std::size(henReturn)));
        henYaw=routeYaw(p,henReturn,std::size(henReturn));
    }
    else if(t<26.0f) family.setPosition(henToNest[0]);
    else
    {
        // Move the mother out of the coop before the race starts, then keep her
        // beside the stands for the full race.
        const float p=std::clamp((t-26.0f)/4.0f,0.0f,1.0f);
        family.setPosition(routePoint(ease(p),henToFans,std::size(henToFans)));
        henYaw=routeYaw(ease(p),henToFans,std::size(henToFans));
    }
    family.setRotation(glm::vec3(0.0f,henYaw,0.0f));
    family.setAnimation((t>=30.0f || (t>=8.0f && t<11.0f)||(t>=15.5f && t<18.0f))
        ? ChickenAnimation::Walking : (t>=11.0f && t<15.5f ? ChickenAnimation::Watching : ChickenAnimation::Idle));
    float familySpeed=0.0f;
    if(t>=8.0f && t<11.0f)
    {
        const float p=std::clamp((t-8.0f)/3.0f,0.0f,1.0f);
        familySpeed=routeLength(henToNest,std::size(henToNest))*6.0f*p*(1.0f-p)/3.0f;
    }
    else if(t>=15.5f && t<18.0f)
    {
        const float p=std::clamp((t-15.5f)/2.5f,0.0f,1.0f);
        familySpeed=routeLength(henReturn,std::size(henReturn))*6.0f*p*(1.0f-p)/2.5f;
    }
    else if(t>=26.0f && t<30.0f)
    {
        const float p=std::clamp((t-26.0f)/4.0f,0.0f,1.0f);
        familySpeed=routeLength(henToFans,std::size(henToFans))*6.0f*p*(1.0f-p)/4.0f;
    }
    family.setLocomotionSpeed(familySpeed);

    // The duck enters from the east on a visible path, then joins the outer starting lane.
    const glm::vec3 duckArrival[]={{22.0f,0,2.2f},{21.0f,0,0.8f},{19.6f,0,-1.6f},{18.5f,0,-4.5f}};
    const glm::vec3 blueStartRoute[]={{9.0f,0,-3.3f},{7.4f,0,-3.3f},{7.3f,0,-6.8f},
        {7.3f,0,-9.8f},{8.5f,0,-10.8f},{8.5f,0,-13.2f},
        {8.6f,0,-14.8f},{8.6f,0,-14.0f}};
    const glm::vec3 duckStartRoute[]={{18.5f,0,-4.5f},{19.0f,0,-7.0f},{18.0f,0,-9.0f},
        {14.0f,0,-10.0f},{12.5f,0,-10.8f},{12.5f,0,-13.2f},
        {10.1f,0,-14.8f},{10.1f,0,-14.0f}};
    const float duckReveal=ease((t-21.8f)/0.45f);
    duck.setOpacity(duckReveal);
    duck.setScale(glm::vec3(0.85f));
    duck.setGroundHeight(-0.045f);
    glm::vec3 duckPosition=duckArrival[0];
    float duckYaw=glm::radians(180.0f);
    float duckSpeed=0.0f;
    ChickenAnimation duckAnimation=ChickenAnimation::Idle;
    if(t>=22.0f && t<26.0f)
    {
        const float p=std::clamp((t-22.0f)/4.0f,0.0f,1.0f);
        const float eased=ease(p);
        duckPosition=routePoint(eased,duckArrival,std::size(duckArrival));
        duckYaw=routeYaw(eased,duckArrival,std::size(duckArrival));
        duckSpeed=routeLength(duckArrival,std::size(duckArrival))*6.0f*p*(1.0f-p)/4.0f;
        duckAnimation=ChickenAnimation::Walking;
    }
    else if(t>=26.0f && t<30.0f)
    {
        const float p=std::clamp((t-26.0f)/4.0f,0.0f,1.0f);
        duckPosition=routePoint(ease(p),duckStartRoute,std::size(duckStartRoute));
        duckYaw=routeYaw(ease(p),duckStartRoute,std::size(duckStartRoute));
        duckSpeed=routeLength(duckStartRoute,std::size(duckStartRoute))*6.0f*p*(1.0f-p)/4.0f;
        duckAnimation=ChickenAnimation::Walking;
    }
    else if(t>=30.0f)
    {
        duckPosition=duckStartRoute[std::size(duckStartRoute)-1];
        duckYaw=glm::half_pi<float>();
    }
    duck.setPosition(duckPosition);
    duck.setRotation(glm::vec3(0.0f,duckYaw,0.0f));
    duck.setLocomotionSpeed(duckSpeed);
    duck.setAnimation(duckAnimation);

    if(t>=26.0f && t<30.0f)
    {
        const float p=std::clamp((t-26.0f)/4.0f,0.0f,1.0f);
        const float eased=ease(p);
        bluePosition=routePoint(eased,blueStartRoute,std::size(blueStartRoute));
        blueYaw=routeYaw(eased,blueStartRoute,std::size(blueStartRoute));
        adult.setPosition(bluePosition);
        adult.setRotation(glm::vec3(0.0f,blueYaw,0.0f));
        adult.setLocomotionSpeed(routeLength(blueStartRoute,std::size(blueStartRoute))*6.0f*p*(1.0f-p)/4.0f);
        adult.setGroundHeight(-0.035f);
        adult.setAnimation(ChickenAnimation::Walking);
    }
    else if(t>=30.0f)
    {
        constexpr float blueRadiusX=8.6f,blueRadiusZ=4.2f;
        constexpr float duckRadiusX=10.1f,duckRadiusZ=5.7f;
        // Pace the single oval laps so the hero reaches the gate in the reserved
        // final act (trailer 140–143s) instead of finishing early in the race reel.
        constexpr float blueLapSeconds=18.0f,duckLapSeconds=20.3f;
        constexpr float runoffSeconds=1.6f;
        const float raceTime=t-30.0f;
        adult.setGroundHeight(-0.035f);
        duck.setGroundHeight(-0.035f);

        const glm::vec3 winnerRunOff[]={{8.6f,0,-14.0f},{8.6f,0,-12.8f},{8.4f,0,-11.6f},{7.4f,0,-11.2f}};
        const glm::vec3 duckRunOff[]={{10.1f,0,-14.0f},{10.1f,0,-13.0f},{11.5f,0,-12.0f},{12.3f,0,-11.4f}};
        if(raceTime<blueLapSeconds)
        {
            const float angle=glm::two_pi<float>()*raceTime/blueLapSeconds;
            const float angularSpeed=glm::two_pi<float>()/blueLapSeconds;
            adult.setPosition({blueRadiusX*std::cos(angle),0,-14.0f+blueRadiusZ*std::sin(angle)});
            adult.setRotation({0.0f,std::atan2(-blueRadiusZ*std::cos(angle),-blueRadiusX*std::sin(angle)),0.0f});
            adult.setLocomotionSpeed(std::sqrt(std::pow(blueRadiusX*std::sin(angle)*angularSpeed,2.0f)
                +std::pow(blueRadiusZ*std::cos(angle)*angularSpeed,2.0f)));
            adult.setAnimation(ChickenAnimation::Running);
        }
        else if(raceTime<blueLapSeconds+runoffSeconds)
        {
            const float p=(raceTime-blueLapSeconds)/runoffSeconds;
            adult.setPosition(routePoint(p,winnerRunOff,std::size(winnerRunOff)));
            adult.setRotation({0.0f,routeYaw(p,winnerRunOff,std::size(winnerRunOff)),0.0f});
            adult.setLocomotionSpeed(routeLength(winnerRunOff,std::size(winnerRunOff))/runoffSeconds);
            adult.setAnimation(ChickenAnimation::Running);
        }
        else
        {
            adult.setPosition(winnerRunOff[std::size(winnerRunOff)-1]);
            adult.setRotation({0.0f,-2.12f,0.0f});
            adult.setLocomotionSpeed(0.0f);
            adult.setAnimation(ChickenAnimation::Celebrating);
        }

        if(raceTime<duckLapSeconds)
        {
            const float angle=glm::two_pi<float>()*raceTime/duckLapSeconds;
            const float angularSpeed=glm::two_pi<float>()/duckLapSeconds;
            duck.setPosition({duckRadiusX*std::cos(angle),0,-14.0f+duckRadiusZ*std::sin(angle)});
            duck.setRotation({0.0f,std::atan2(-duckRadiusZ*std::cos(angle),-duckRadiusX*std::sin(angle)),0.0f});
            duck.setLocomotionSpeed(std::sqrt(std::pow(duckRadiusX*std::sin(angle)*angularSpeed,2.0f)
                +std::pow(duckRadiusZ*std::cos(angle)*angularSpeed,2.0f)));
            duck.setAnimation(ChickenAnimation::Running);
        }
        else if(raceTime<duckLapSeconds+runoffSeconds)
        {
            const float p=(raceTime-duckLapSeconds)/runoffSeconds;
            duck.setPosition(routePoint(p,duckRunOff,std::size(duckRunOff)));
            duck.setRotation({0.0f,routeYaw(p,duckRunOff,std::size(duckRunOff)),0.0f});
            duck.setLocomotionSpeed(routeLength(duckRunOff,std::size(duckRunOff))/runoffSeconds);
            duck.setAnimation(ChickenAnimation::Walking);
        }
        else
        {
            duck.setPosition(duckRunOff[std::size(duckRunOff)-1]);
            duck.setRotation({0.0f,-2.12f,0.0f});
            duck.setLocomotionSpeed(0.0f);
            duck.setAnimation(ChickenAnimation::Disappointed);
        }

        if(raceTime>=blueLapSeconds+runoffSeconds)
            family.setAnimation(ChickenAnimation::Celebrating);
    }

    resolveAllCollisions(baby,adult,family,duck);

    // Smoothstep camera interpolation creates gentle starts and stops at every authored shot.
    int shot=0;
    while(shot+2<static_cast<int>(std::size(shots)) && t>=shots[shot+1].time) ++shot;
    const Shot& from=shots[shot];
    const Shot& to=shots[shot+1];
    const float segment=(t-from.time)/(to.time-from.time);
    cameraPosition=mix(from.camera,to.camera,segment);
    cameraTarget=mix(from.target,to.target,segment);

    // Track the story subjects during the board approach and the split starting-line walk.
    if(t>=19.6f && t<22.5f)
    {
        cameraTarget=adult.getPosition()+glm::vec3(0,0.85f,0);
        cameraPosition=adult.getPosition()+glm::vec3(-3.0f,4.0f,-6.0f);
    }
    else if(t>=26.0f && t<30.0f)
    {
        const glm::vec3 midpoint=(adult.getPosition()+duck.getPosition())*0.5f;
        // Stay west of the scoreboard while the racers walk to their lanes.
        cameraPosition=midpoint+glm::vec3(-8.0f,6.0f,8.0f);
        cameraTarget=midpoint+glm::vec3(0.0f,0.9f,0.0f);
    }
    else if(t>=30.0f && t<45.0f)
    {
        const glm::vec3 midpoint=(adult.getPosition()+duck.getPosition())*0.5f;
        const glm::vec3 startOffset(-8.0f,6.0f,8.0f);
        const glm::vec3 overheadOffset(0.0f,13.0f,10.0f);
        const glm::vec3 finishOffset(7.0f,5.0f,7.0f);
        // Lift above the infield for the lap, then descend smoothly for the finish shot.
        const glm::vec3 offset=mix(startOffset,overheadOffset,ease((t-30.0f)/0.8f));
        const glm::vec3 finishBlend=mix(offset,finishOffset,ease((t-39.0f)/2.0f));
        cameraPosition=midpoint+finishBlend;
        cameraTarget=midpoint+glm::vec3(0.0f,0.9f,0.0f);
    }
    camera.setPose(cameraPosition,cameraTarget);
}
