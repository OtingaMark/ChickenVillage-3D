
#include "objects/Chicken.h"

#include <cmath>
#include <algorithm>
#include <glm/gtc/constants.hpp>

namespace
{
    // Build an ellipsoid-based leg bone with one end centered on its joint pivot.
    Mesh makeLimbMesh(float length,float radius)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        const glm::vec3 orange(0.88f,0.34f,0.035f);
        constexpr int rings=8,sectors=12;
        const unsigned int start=0;
        const glm::vec3 dimensions(radius,length*0.5f+radius,radius);
        for(int r=0;r<=rings;++r)
        {
            const float phi=glm::pi<float>()*r/rings;
            for(int s=0;s<=sectors;++s)
            {
                const float theta=glm::two_pi<float>()*s/sectors;
                const glm::vec3 n(std::sin(phi)*std::cos(theta),std::cos(phi),std::sin(phi)*std::sin(theta));
                const glm::vec3 center(0.0f,-length*0.5f,0.0f);
                vertices.push_back({center+n*dimensions,orange,
                    glm::normalize(glm::vec3(n.x/dimensions.x,n.y/dimensions.y,n.z/dimensions.z))});
            }
        }
        for(int r=0;r<rings;++r) for(int s=0;s<sectors;++s)
        {
            const unsigned int a=start+r*(sectors+1)+s,b=a+sectors+1;
            indices.insert(indices.end(),{a,b,a+1,a+1,b,b+1});
        }
        return Mesh(vertices,indices);
    }

    // Build a broad three-toed foot whose ankle pivot stays independent of the leg bones.
    Mesh makeFootMesh()
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        const glm::vec3 orange(0.88f,0.34f,0.035f);
        auto ellipsoid=[&](const glm::vec3& center,const glm::vec3& radius)
        {
            constexpr int rings=8,sectors=12;
            const unsigned int start=static_cast<unsigned int>(vertices.size());
            for(int r=0;r<=rings;++r)
            {
                const float phi=glm::pi<float>()*r/rings;
                for(int s=0;s<=sectors;++s)
                {
                    const float theta=glm::two_pi<float>()*s/sectors;
                    const glm::vec3 n(std::sin(phi)*std::cos(theta),std::cos(phi),std::sin(phi)*std::sin(theta));
                    vertices.push_back({center+n*radius,orange,
                        glm::normalize(glm::vec3(n.x/radius.x,n.y/radius.y,n.z/radius.z))});
                }
            }
            for(int r=0;r<rings;++r) for(int s=0;s<sectors;++s)
            {
                const unsigned int a=start+r*(sectors+1)+s,b=a+sectors+1;
                indices.insert(indices.end(),{a,b,a+1,a+1,b,b+1});
            }
        };
        ellipsoid({0.075f,-0.004f,0.0f},{0.105f,0.028f,0.060f});
        for(int toe=-1;toe<=1;++toe)
            ellipsoid({0.16f,-0.018f,toe*0.043f},{0.065f,0.018f,0.022f});
        return Mesh(vertices,indices);
    }
}

Chicken::Chicken(
    const std::vector<Vertex>& vertices,
    const std::vector<unsigned int>& indices,
    const std::vector<Vertex>& headVertices,
    const std::vector<unsigned int>& headIndices,
    const std::array<std::vector<Vertex>,2>& wingVertices,
    const std::array<std::vector<unsigned int>,2>& wingIndices
)
    : basePosition(0.0f),
      position(0.0f),
      baseRotation(0.0f),
      rotation(0.0f),
      scale(1.0f),
      animation(ChickenAnimation::Idle),
      animationTime(0.0f),
      gaitPhase(0.0f),
      hatchPose(1.0f),
      groundHeight(-0.045f),
      locomotionSpeed(1.5f),
      opacity(1.0f),
      featherWetness(0.0f)
{
    mesh = std::make_unique<Mesh>(vertices, indices);
    if(!headVertices.empty() && !headIndices.empty())
        headMesh = std::make_unique<Mesh>(headVertices,headIndices);
    for(int side=0;side<2;++side)
        if(!wingVertices[side].empty() && !wingIndices[side].empty())
            wingMeshes[side]=std::make_unique<Mesh>(wingVertices[side],wingIndices[side]);
    upperLegMesh = std::make_unique<Mesh>(makeLimbMesh(0.18f,0.032f));
    lowerLegMesh = std::make_unique<Mesh>(makeLimbMesh(0.17f,0.024f));
    footMesh = std::make_unique<Mesh>(makeFootMesh());
}

void Chicken::setPosition(const glm::vec3& newPosition)
{
    basePosition = newPosition;
    position = newPosition;

}

glm::vec3 Chicken::getPosition() const
{
    return position;
}

void Chicken::setRotation(const glm::vec3& newRotation)
{
    baseRotation = newRotation;
    rotation = newRotation;
}

void Chicken::setScale(const glm::vec3& newScale)
{
    scale = newScale;
}

glm::vec3 Chicken::getScale() const
{
    return scale;
}

void Chicken::setHatchPose(float progress)
{
    hatchPose=std::clamp(progress,0.0f,1.0f);
}

void Chicken::setOpacity(float value)
{
    opacity=std::clamp(value,0.0f,1.0f);
}

float Chicken::getOpacity() const
{
    return opacity;
}

void Chicken::setGroundHeight(float height)
{
    groundHeight=height;
}

void Chicken::setLocomotionSpeed(float worldUnitsPerSecond)
{
    locomotionSpeed=std::max(0.0f,worldUnitsPerSecond);
}

void Chicken::setFeatherWetness(float value)
{
    featherWetness=std::clamp(value,0.0f,1.0f);
}

void Chicken::setAnimation(ChickenAnimation newAnimation)
{
    if (animation != newAnimation)
    {
        const auto isTravelling=[](ChickenAnimation state)
        {
            return state==ChickenAnimation::Walking || state==ChickenAnimation::Running
                || state==ChickenAnimation::FirstSteps;
        };
        // Start a clean first step when leaving a planted pose, but preserve phase
        // when walking changes into running so the feet do not jump mid-stride.
        if(!isTravelling(animation) && isTravelling(newAnimation))
            gaitPhase=0.0f;
        animation = newAnimation;

        // Restart the animation cycle.
        animationTime = 0.0f;
    }
}

ChickenAnimation Chicken::getAnimation() const
{
    return animation;
}

void Chicken::update(float deltaTime)
{
    // Prevent unusually large time steps from causing sudden jumps.
    deltaTime = std::clamp(deltaTime, 0.0f, 0.05f);

    animationTime += deltaTime;

    // Advance gait phase from route distance so cadence follows acceleration.
    if (animation == ChickenAnimation::Walking || animation == ChickenAnimation::Running
        || animation == ChickenAnimation::FirstSteps)
    {
        constexpr float stanceFraction = 0.32f;
        constexpr float stanceHalfStride = 0.165f;
        const float bodyScale = std::max(scale.x, 0.05f);
        // A planted foot covers twice the half-stride during 32% of a gait cycle;
        // converting that distance to radians keeps its world-space speed with the root.
        gaitPhase = std::fmod(gaitPhase + locomotionSpeed * glm::pi<float>() * stanceFraction
                              / (bodyScale * stanceHalfStride) * deltaTime,
                              glm::two_pi<float>());
    }

    // Keep scripted path positions fixed; draw() adds the gait and joint motion.
    position = basePosition;
    rotation = baseRotation;

    switch (animation)
    {
        case ChickenAnimation::Idle:
        {
            // Restrained breathing keeps resting feet planted on the ground.
            rotation.z += 0.012f * std::sin(animationTime * 2.0f);
            rotation.x += 0.018f * std::sin(animationTime * 1.5f);
            break;
        }

        case ChickenAnimation::Hatching:
            rotation.z += 0.018f*std::sin(animationTime*5.0f);
            break;

        case ChickenAnimation::Recovering:
            // Small, quickly fading tremors suggest the chick is tired after emerging.
            rotation.z += 0.045f*std::sin(animationTime*8.0f)*std::exp(-animationTime*0.8f);
            rotation.x += 0.025f*std::sin(animationTime*6.0f)*std::exp(-animationTime*0.7f);
            break;

        case ChickenAnimation::Wobbling:
            // The wobble starts broad, then settles as the chick regains balance.
            rotation.z += 0.11f*std::sin(animationTime*5.2f)*std::exp(-animationTime*0.55f);
            rotation.x += 0.06f*std::sin(animationTime*4.3f+0.7f)*std::exp(-animationTime*0.5f);
            break;

        case ChickenAnimation::FirstSteps:
            // A small forward lean and restrained bounce accompany hesitant steps.
            rotation.x += 0.025f+0.02f*std::sin(gaitPhase);
            rotation.z += 0.035f*std::sin(gaitPhase);
            break;

        case ChickenAnimation::Watching:
            // Small forward leans make the adult visibly inspect the hatching egg.
            rotation.z += 0.025f*std::max(0.0f,std::sin(animationTime*2.8f));
            break;

        case ChickenAnimation::Walking:
        {
            const float stride = std::sin(animationTime * 12.0f);
            rotation.z += 0.055f * stride;
            rotation.x += 0.035f * std::sin(animationTime * 12.0f + 0.8f);
            break;
        }

        case ChickenAnimation::Running:
        {
            // Side roll and chest pitch counterbalance the fast alternating stride.
            const float stride = std::sin(animationTime * 16.5f);
            rotation.z += 0.12f * stride;
            rotation.x += 0.075f * std::sin(animationTime * 16.5f + 1.2f);
            break;
        }

        case ChickenAnimation::Celebrating:
            rotation.z += 0.16f*std::sin(animationTime*10.0f);
            rotation.x += 0.08f*std::sin(animationTime*7.0f);
            break;

        case ChickenAnimation::Disappointed:
            // Recoil on crossing the line, then settle into a clear slumped pose.
            rotation.z -= 0.14f+0.05f*std::sin(animationTime*4.0f)*std::exp(-animationTime*0.8f);
            rotation.x += 0.06f*std::sin(animationTime*7.0f)*std::exp(-animationTime*1.2f);
            break;
    }
}

void Chicken::draw(Shader& shader) const
{
    // A zero scale is used for scene reveals; skip singular matrices entirely.
    if (!mesh || !mesh->valid() || opacity<0.001f || scale.x<0.001f || scale.y<0.001f || scale.z<0.001f)
    {
        return;
    }

    // A lifted torso leaves the long shin meshes visible below the feathered body.
    float bob=0.0f;
    float legAmplitude=0.025f;
    float gaitFrequency=2.0f;
    float jump=0.0f;
    if(animation==ChickenAnimation::Hatching)
    {
        gaitFrequency=5.0f; legAmplitude=0.24f;
        bob=0.012f*std::sin(animationTime*5.0f);
    }
    else if(animation==ChickenAnimation::Recovering)
    {
        gaitFrequency=3.0f;
        bob=0.006f*std::sin(animationTime*3.0f);
    }
    else if(animation==ChickenAnimation::Wobbling)
    {
        gaitFrequency=4.0f;
        bob=0.008f*std::abs(std::sin(animationTime*4.0f));
    }
    else if(animation==ChickenAnimation::FirstSteps)
    {
        gaitFrequency=6.0f;
        legAmplitude=0.16f;
        bob=0.003f*std::abs(std::sin(gaitPhase));
    }
    else if(animation==ChickenAnimation::Walking)
    {
        gaitFrequency=12.0f; legAmplitude=0.35f;
        bob=0.006f*std::abs(std::sin(animationTime*gaitFrequency));
    }
    else if(animation==ChickenAnimation::Running)
    {
        gaitFrequency=16.5f; legAmplitude=0.58f;
        bob=0.012f*std::abs(std::sin(animationTime*gaitFrequency));
    }
    else if(animation==ChickenAnimation::Celebrating)
    {
        gaitFrequency=10.0f; legAmplitude=0.92f;
        jump=0.52f*std::abs(std::sin(animationTime*gaitFrequency));
        bob=0.055f*std::abs(std::sin(animationTime*gaitFrequency*2.0f));
    }
    else if(animation==ChickenAnimation::Disappointed)
    {
        gaitFrequency=8.0f; legAmplitude=0.24f*std::exp(-animationTime*1.4f);
        bob=0.018f*std::abs(std::sin(animationTime*3.0f))*std::exp(-animationTime*0.7f);
    }
    else bob=0.008f*std::sin(animationTime*gaitFrequency);

    // Raise cadence with route speed and bird scale so the stance stride stays reachable.
    const bool travelling=animation==ChickenAnimation::Running || animation==ChickenAnimation::Walking
        || animation==ChickenAnimation::FirstSteps;
    constexpr float stanceFraction=0.32f;
    constexpr float maximumStrideLocal=0.165f;
    if(travelling)
    {
        const float cadenceForReach=locomotionSpeed*stanceFraction*glm::pi<float>()
            /(std::max(scale.x,0.05f)*maximumStrideLocal);
        gaitFrequency=std::max(gaitFrequency,cadenceForReach);
    }

    glm::mat4 root(1.0f);

    // Apply translation.
    root = glm::translate(root, position);

    // Apply rotation.
    root = glm::rotate(
        root,
        rotation.x,
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    root = glm::rotate(
        root,
        rotation.y,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    root = glm::rotate(
        root,
        rotation.z,
        glm::vec3(0.0f, 0.0f, 1.0f)
    );
    if(animation==ChickenAnimation::Disappointed)
        root=glm::translate(root,glm::vec3(-0.18f*std::exp(-animationTime*2.0f),0.0f,0.0f));

    // Draw the body above a steady foot baseline to prevent a floating gait.
    const bool blendingCharacter=opacity<0.999f;
    if(blendingCharacter)
        glDepthMask(GL_FALSE);
    shader.setFloat("objectOpacity",opacity);
    shader.setFloat("featherWetness",featherWetness);
    glm::mat4 model=glm::translate(root,glm::vec3(0.0f,0.11f+jump+bob,0.0f));
    // Damp feather layers sit closer together; restore full height gradually as they dry.
    glm::vec3 featheredScale=scale;
    featheredScale.y*=1.0f-0.045f*featherWetness;
    model=glm::scale(model,featheredScale);

    shader.setMat4("model", model);
    if(hatchPose>=0.12f)
        mesh->draw();

    // A moving head pivot adds pecks and counter-balance as the body runs.
    if(hatchPose>=0.015f && headMesh && headMesh->valid())
    {
        const float nodAmount=animation==ChickenAnimation::Running ? 0.46f :
                              (animation==ChickenAnimation::Hatching ? 0.24f :
                              (animation==ChickenAnimation::Watching ? 0.32f :
                              (animation==ChickenAnimation::Walking ? 0.10f :
                              (animation==ChickenAnimation::Disappointed ? 0.24f : 0.055f))));
        const float nod=animation==ChickenAnimation::Hatching
            ? -0.28f*std::max(0.0f,std::sin(animationTime*7.0f))
            : (animation==ChickenAnimation::Watching
            ? -0.38f*std::max(0.0f,std::sin(animationTime*2.8f))
            : (animation==ChickenAnimation::Disappointed
            ? -0.42f-0.10f*std::sin(animationTime*2.0f)
            : nodAmount*std::sin(animationTime*gaitFrequency*0.72f+0.65f)));
        glm::mat4 head=model;
        head=glm::translate(head,glm::vec3(0.30f,0.78f,0.0f));
        head=glm::rotate(head,nod,glm::vec3(0,0,1));
        const float headSway=animation==ChickenAnimation::Running ? 0.18f :
                             (animation==ChickenAnimation::Celebrating ? 0.20f : 0.035f);
        head=glm::rotate(head,headSway*std::sin(animationTime*(animation==ChickenAnimation::Running ? gaitFrequency : 2.3f)),glm::vec3(0,1,0));
        head=glm::translate(head,glm::vec3(-0.30f,-0.78f,0.0f));
        shader.setMat4("model",head);
        headMesh->draw();
    }

    // Each side is a separate articulated mesh; racers balance and the winner flaps.
    for(int sideIndex=0;sideIndex<2;++sideIndex)
    {
        if(hatchPose<0.42f || !wingMeshes[sideIndex] || !wingMeshes[sideIndex]->valid()) continue;
        const float side=sideIndex==0 ? -1.0f : 1.0f;
        float flap=0.035f*std::sin(animationTime*2.0f);
        if(animation==ChickenAnimation::Walking)
            flap=0.10f*std::sin(animationTime*gaitFrequency+0.8f);
        else if(animation==ChickenAnimation::Hatching)
            flap=0.10f*std::sin(animationTime*4.0f);
        else if(animation==ChickenAnimation::Recovering || animation==ChickenAnimation::Wobbling)
            flap=0.12f*std::sin(animationTime*4.0f);
        else if(animation==ChickenAnimation::FirstSteps)
            flap=0.15f*std::sin(gaitPhase+0.7f);
        else if(animation==ChickenAnimation::Running)
            flap=0.48f*std::sin(animationTime*gaitFrequency+0.6f);
        else if(animation==ChickenAnimation::Celebrating)
            flap=1.48f*std::sin(animationTime*gaitFrequency);
        else if(animation==ChickenAnimation::Disappointed)
            flap=-0.78f+0.16f*std::sin(animationTime*3.0f)*std::exp(-animationTime*0.55f);

        glm::mat4 wing=model;
        wing=glm::translate(wing,glm::vec3(-0.03f,0.53f,side*0.34f));
        wing=glm::rotate(wing,-side*flap,glm::vec3(1,0,0));
        wing=glm::translate(wing,glm::vec3(0.03f,-0.53f,-side*0.34f));
        shader.setMat4("model",wing);
        wingMeshes[sideIndex]->draw();
    }

    // Two-bone IK articulates hip and hock while the foot stays planted through stance.
    if(hatchPose>=0.90f && upperLegMesh && lowerLegMesh && footMesh
       && upperLegMesh->valid() && lowerLegMesh->valid() && footMesh->valid())
    {
        constexpr float upperLength=0.18f;
        constexpr float lowerLength=0.17f;
        constexpr float footLowestY=-0.036f;
        const float stanceAngle=stanceFraction*glm::two_pi<float>();
        const float bodyOffset=jump+bob;
        // Legs retain enough physical length on a small chick to reach the grass.
        // Hatchlings need a slightly longer shank to bridge their torso to the ground.
        // Compute only the minimum scale needed for reach, keeping the hip anchored
        // to the breast; the old fixed 0.62 scale made baby legs look oversized.
        const float verticalGap=std::abs(groundHeight-position.y-0.11f-bodyOffset-0.13f*scale.y);
        const float reachScale=verticalGap/(upperLength+lowerLength+std::abs(footLowestY));
        const float legVerticalScale=std::max(scale.y,std::min(reachScale,0.88f));
        const float groundAdjustment=(groundHeight-position.y-0.11f-bodyOffset)/legVerticalScale;
        const float plantedFootAdjustment=groundAdjustment;

        for(int sideIndex=0;sideIndex<2;++sideIndex)
        {
            const float side=sideIndex==0 ? -1.0f : 1.0f;
            const float phase=std::fmod((travelling ? gaitPhase : animationTime*gaitFrequency)
                +(sideIndex==0 ? 0.0f : glm::pi<float>()),glm::two_pi<float>());
            const float step=std::sin(phase);
            float strideOffset=0.0f;
            float swingLift=0.0f;

            if(travelling)
            {
                // Local stride includes inverse model scale so world foot speed matches the route.
                const float strideAmplitude=locomotionSpeed*stanceFraction*glm::pi<float>()
                    /(gaitFrequency*std::max(scale.x,0.05f));
                if(phase<stanceAngle)
                {
                    const float stance=phase/stanceAngle;
                    strideOffset=strideAmplitude*(1.0f-2.0f*stance);
                }
                else
                {
                    const float recovery=(phase-stanceAngle)/(glm::two_pi<float>()-stanceAngle);
                    const float eased=recovery*recovery*(3.0f-2.0f*recovery);
                    strideOffset=strideAmplitude*(-1.0f+2.0f*eased);
                    swingLift=(animation==ChickenAnimation::Running ? 0.15f : 0.075f)
                        *std::sin(glm::pi<float>()*recovery);
                }
            }
            else
            {
                strideOffset=animation==ChickenAnimation::Hatching ? 0.07f*step :
                    (animation==ChickenAnimation::Celebrating ? 0.28f :
                    (animation==ChickenAnimation::Disappointed ? 0.14f*std::exp(-animationTime*1.4f) : 0.0f))*step;
                swingLift=animation==ChickenAnimation::Hatching ? 0.05f*std::max(0.0f,step) :
                    (animation==ChickenAnimation::Celebrating ? 0.18f*std::max(0.0f,step) :
                    (animation==ChickenAnimation::Disappointed ? 0.045f*std::max(0.0f,step)
                     *std::exp(-animationTime*1.4f) : 0.0f));
            }

            // The foot target is grounded in world space, including terrain and scripted jumps.
            // Anchor the hips inside the lower breast, regardless of the ground correction.
            const float hipHeight=0.13f*scale.y/legVerticalScale;
            const float ankleHeight=plantedFootAdjustment+swingLift-footLowestY;
            const float deltaX=strideOffset;
            const float deltaY=ankleHeight-hipHeight;
            const float maxReach=upperLength+lowerLength-0.001f;
            const float minReach=std::abs(upperLength-lowerLength)+0.001f;
            const float reach=std::clamp(std::sqrt(deltaX*deltaX+deltaY*deltaY),minReach,maxReach);
            const float targetDirection=std::atan2(deltaX,-deltaY);
            // Cosine rule solves the included knee angle for two fixed-length bones.
            const float cosineKnee=std::clamp((reach*reach-upperLength*upperLength-lowerLength*lowerLength)
                /(2.0f*upperLength*lowerLength),-1.0f,1.0f);
            const float kneeBend=std::acos(cosineKnee);
            // The triangle's lower-bone offset converts the target direction into a hip angle.
            const float hipOffset=std::atan2(lowerLength*std::sin(kneeBend),
                upperLength+lowerLength*std::cos(kneeBend));
            const float hipAngle=targetDirection-hipOffset;

            glm::mat4 hip=glm::translate(root,glm::vec3(0.0f,0.11f+bodyOffset,0.0f));
            hip=glm::scale(hip,glm::vec3(scale.x,legVerticalScale,scale.z));
            // Keep each hip inside the narrow underside of the chick as well as the adult torso.
            hip=glm::translate(hip,glm::vec3(0.02f,hipHeight,side*0.11f));
            hip=glm::rotate(hip,hipAngle,glm::vec3(0,0,1));
            shader.setMat4("model",hip);
            upperLegMesh->draw();

            glm::mat4 knee=glm::translate(hip,glm::vec3(0.0f,-upperLength,0.0f));
            knee=glm::rotate(knee,kneeBend,glm::vec3(0,0,1));
            shader.setMat4("model",knee);
            lowerLegMesh->draw();

            glm::mat4 ankle=glm::translate(knee,glm::vec3(0.0f,-lowerLength,0.0f));
            const float toePitch=travelling ? 0.12f*std::sin(phase) : 0.08f*std::max(0.0f,step);
            ankle=glm::rotate(ankle,-(hipAngle+kneeBend)+toePitch,glm::vec3(0,0,1));
            shader.setMat4("model",ankle);
            footMesh->draw();
        }
    }

    // Restore opaque rendering state before the next character and environment draw.
    shader.setFloat("objectOpacity",1.0f);
    shader.setFloat("featherWetness",0.0f);
    if(blendingCharacter)
        glDepthMask(GL_TRUE);
}
