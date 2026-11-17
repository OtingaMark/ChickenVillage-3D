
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
    const std::vector<unsigned int>& headIndices
)
    : basePosition(0.0f),
      position(0.0f),
      baseRotation(0.0f),
      rotation(0.0f),
      scale(1.0f),
      animation(ChickenAnimation::Idle),
      animationTime(0.0f),
      travelDistance(0.0f)
{
    mesh = std::make_unique<Mesh>(vertices, indices);
    if(!headVertices.empty() && !headIndices.empty())
        headMesh = std::make_unique<Mesh>(headVertices,headIndices);
    legMesh = std::make_unique<Mesh>(makeLegMesh());
}

void Chicken::setPosition(const glm::vec3& newPosition)
{
    basePosition = newPosition;
    position = newPosition;

    // Reset movement whenever a new starting position is assigned.
    travelDistance = 0.0f;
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

void Chicken::setAnimation(ChickenAnimation newAnimation)
{
    if (animation != newAnimation)
    {
        animation = newAnimation;

        // Restart the animation cycle.
        animationTime = 0.0f;
        travelDistance = 0.0f;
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

    // Keep the assigned path position fixed; draw() applies a small body-only bob.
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

        case ChickenAnimation::Walking:
        {
            const float stride = std::sin(animationTime * 8.0f);
            rotation.z += 0.035f * stride;
            rotation.x += 0.025f * std::sin(animationTime * 8.0f + 0.8f);
            break;
        }

        case ChickenAnimation::Running:
        {
            const float stride = std::sin(animationTime * 13.0f);
            rotation.z += 0.065f * stride;
            rotation.x += 0.045f * std::sin(animationTime * 13.0f + 1.2f);
            break;
        }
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
    if(animation==ChickenAnimation::Walking)
    {
        gaitFrequency=9.0f; legAmplitude=0.50f;
        bob=0.025f*std::abs(std::sin(animationTime*gaitFrequency));
    }
    else if(animation==ChickenAnimation::Running)
    {
        gaitFrequency=15.0f; legAmplitude=0.82f;
        bob=0.075f*std::abs(std::sin(animationTime*gaitFrequency));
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

    // Draw the body above a steady foot baseline to prevent a floating gait.
    glm::mat4 model=glm::translate(root,glm::vec3(0.0f,0.11f+bob,0.0f));
    model=glm::scale(model,scale);

    shader.setMat4("model", model);

    mesh->draw();

    // A moving head pivot adds pecks and counter-balance as the body runs.
    if(headMesh && headMesh->valid())
    {
        const float nodAmount=animation==ChickenAnimation::Running ? 0.13f :
                              (animation==ChickenAnimation::Walking ? 0.075f : 0.025f);
        const float nod=nodAmount*std::sin(animationTime*gaitFrequency*0.5f+0.65f);
        glm::mat4 head=model;
        head=glm::translate(head,glm::vec3(0.30f,0.78f,0.0f));
        head=glm::rotate(head,nod,glm::vec3(0,0,1));
        head=glm::rotate(head,0.035f*std::sin(animationTime*1.7f),glm::vec3(0,1,0));
        head=glm::translate(head,glm::vec3(-0.30f,-0.78f,0.0f));
        shader.setMat4("model",head);
        headMesh->draw();
    }

    // Swing one leg forward while the other moves back, then alternate each step.
    if(legMesh && legMesh->valid())
    {
        for(int sideIndex=0;sideIndex<2;++sideIndex)
        {
            const float side=sideIndex==0 ? -1.0f : 1.0f;
            const float phase=animationTime*gaitFrequency+(sideIndex==0 ? 0.0f : glm::pi<float>());
            const float swing=legAmplitude*std::sin(phase);
            glm::mat4 leg=root;
            leg=glm::scale(leg,scale);
            const float flight=animation==ChickenAnimation::Running
                ? 0.10f*std::max(0.0f,std::sin(phase))
                : (animation==ChickenAnimation::Walking ? 0.045f*std::max(0.0f,std::sin(phase)) : 0.0f);
            leg=glm::translate(leg,glm::vec3(0.02f,0.31f+flight,side*0.17f));
            leg=glm::rotate(leg,swing,glm::vec3(0,0,1));
            shader.setMat4("model",leg);
            legMesh->draw();
        }
    }
}
