
#include "objects/Chicken.h"

#include <cmath>
#include <algorithm>
#include <glm/gtc/constants.hpp>

namespace
{
    // Build a softly rounded shin, foot and three toes around one hip pivot.
    Mesh makeLegMesh()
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
        // Long shins and broad feet extend below the body silhouette so the gait reads clearly.
        ellipsoid({0.0f,-0.11f,0.0f},{0.038f,0.16f,0.038f});
        ellipsoid({0.09f,-0.27f,0.0f},{0.12f,0.035f,0.065f});
        for(int toe=-1;toe<=1;++toe)
            ellipsoid({0.18f,-0.28f,toe*0.043f},{0.065f,0.022f,0.024f});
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
      hatchPose(1.0f),
      groundHeight(-0.045f),
      locomotionSpeed(1.5f)
{
    mesh = std::make_unique<Mesh>(vertices, indices);
    if(!headVertices.empty() && !headIndices.empty())
        headMesh = std::make_unique<Mesh>(headVertices,headIndices);
    for(int side=0;side<2;++side)
        if(!wingVertices[side].empty() && !wingIndices[side].empty())
            wingMeshes[side]=std::make_unique<Mesh>(wingVertices[side],wingIndices[side]);
    legMesh = std::make_unique<Mesh>(makeLegMesh());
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

void Chicken::setGroundHeight(float height)
{
    groundHeight=height;
}

void Chicken::setLocomotionSpeed(float worldUnitsPerSecond)
{
    locomotionSpeed=std::max(0.0f,worldUnitsPerSecond);
}

void Chicken::setAnimation(ChickenAnimation newAnimation)
{
    if (animation != newAnimation)
    {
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
    if (!mesh || !mesh->valid() || scale.x<0.001f || scale.y<0.001f || scale.z<0.001f)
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
        gaitFrequency=5.0f;
        bob=0.012f*std::sin(animationTime*5.0f);
    }
    else if(animation==ChickenAnimation::Walking)
    {
        gaitFrequency=12.0f; legAmplitude=0.35f;
        bob=0.015f*std::abs(std::sin(animationTime*gaitFrequency));
    }
    else if(animation==ChickenAnimation::Running)
    {
        gaitFrequency=16.5f; legAmplitude=0.58f;
        bob=0.035f*std::abs(std::sin(animationTime*gaitFrequency));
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
    glm::mat4 model=glm::translate(root,glm::vec3(0.0f,0.11f+jump+bob,0.0f));
    model=glm::scale(model,scale);

    shader.setMat4("model", model);
    if(hatchPose>=0.36f)
        mesh->draw();

    // A moving head pivot adds pecks and counter-balance as the body runs.
    if(headMesh && headMesh->valid())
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
        if(hatchPose<0.68f || !wingMeshes[sideIndex] || !wingMeshes[sideIndex]->valid()) continue;
        const float side=sideIndex==0 ? -1.0f : 1.0f;
        float flap=0.035f*std::sin(animationTime*2.0f);
        if(animation==ChickenAnimation::Walking)
            flap=0.10f*std::sin(animationTime*gaitFrequency+0.8f);
        else if(animation==ChickenAnimation::Hatching)
            flap=0.10f*std::sin(animationTime*4.0f);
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

    // Swing one leg forward while the other moves back, then alternate each step.
    if(hatchPose>=0.86f && legMesh && legMesh->valid())
    {
        for(int sideIndex=0;sideIndex<2;++sideIndex)
        {
            const float side=sideIndex==0 ? -1.0f : 1.0f;
            const float phase=std::fmod(animationTime*gaitFrequency+(sideIndex==0 ? 0.0f : glm::pi<float>()),glm::two_pi<float>());
            const bool travelling=animation==ChickenAnimation::Running || animation==ChickenAnimation::Walking;
            const float stanceAngle=0.62f*glm::two_pi<float>();
            const float step=std::sin(phase);
            float strideOffset=0.0f;
            float swing=legAmplitude*step;
            float swingLift=0.0f;
            if(travelling)
            {
                // During stance the foot travels backward relative to the body at
                // exactly the bird's forward speed, preventing the skating look.
                const float strideAmplitude=locomotionSpeed*0.62f*glm::pi<float>()/gaitFrequency;
                if(phase<stanceAngle)
                {
                    const float stance=phase/stanceAngle;
                    strideOffset=strideAmplitude*(1.0f-2.0f*stance);
                    swing=0.035f*std::sin(phase*0.5f);
                }
                else
                {
                    const float recovery=(phase-stanceAngle)/(glm::two_pi<float>()-stanceAngle);
                    const float eased=recovery*recovery*(3.0f-2.0f*recovery);
                    strideOffset=strideAmplitude*(-1.0f+2.0f*eased);
                    swing=legAmplitude*std::sin(glm::pi<float>()*recovery);
                    swingLift=(animation==ChickenAnimation::Running ? 0.15f : 0.075f)
                        *std::sin(glm::pi<float>()*recovery);
                }
            }
            else
            {
                strideOffset=(animation==ChickenAnimation::Celebrating ? 0.28f :
                    (animation==ChickenAnimation::Disappointed ? 0.14f*std::exp(-animationTime*1.4f) : 0.0f))*step;
                swingLift=animation==ChickenAnimation::Celebrating ? 0.18f*std::max(0.0f,step) :
                    (animation==ChickenAnimation::Disappointed ? 0.045f*std::max(0.0f,step)*std::exp(-animationTime*1.4f) : 0.0f);
            }
            glm::mat4 leg=glm::translate(root,glm::vec3(0.0f,jump,0.0f));
            leg=glm::scale(leg,scale);
            // Solve the lowest toe point so the support foot stays on the ground
            // while the opposite foot lifts into its swing phase.
            const float lowestToeY=swing>=0.0f
                ? -0.038f*std::sin(swing)-0.302f*std::cos(swing)
                : 0.245f*std::sin(swing)-0.302f*std::cos(swing);
            const float groundAdjustment=(groundHeight-position.y)/std::max(scale.y,0.001f);
            const float hipHeight=-lowestToeY+swingLift+groundAdjustment;
            leg=glm::translate(leg,glm::vec3(0.02f+strideOffset,hipHeight,side*0.17f));
            leg=glm::rotate(leg,swing,glm::vec3(0,0,1));
            shader.setMat4("model",leg);
            legMesh->draw();
        }
    }
}
