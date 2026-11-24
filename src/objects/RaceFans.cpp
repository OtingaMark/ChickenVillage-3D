#include "objects/RaceFans.h"

// Generates fixed spectator birds; draw() applies small deterministic cheering offsets over time.
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <vector>

namespace
{
    void addSphere(std::vector<Vertex>& v,std::vector<unsigned int>& ix,
                   glm::vec3 center,glm::vec3 radius,glm::vec3 color)
    {
        constexpr int rings=10,slices=14;
        const unsigned int start=static_cast<unsigned int>(v.size());
        for(int r=0;r<=rings;++r)
        {
            const float phi=3.14159265f*r/rings;
            for(int s=0;s<=slices;++s)
            {
                const float theta=6.2831853f*s/slices;
                const glm::vec3 n(std::sin(phi)*std::cos(theta),std::cos(phi),std::sin(phi)*std::sin(theta));
                v.push_back({center+n*radius,color,glm::normalize(glm::vec3(n.x/radius.x,n.y/radius.y,n.z/radius.z))});
            }
        }
        for(int r=0;r<rings;++r) for(int s=0;s<slices;++s)
        {
            const unsigned int a=start+r*(slices+1)+s,b=a+slices+1;
            ix.insert(ix.end(),{a,b,a+1,a+1,b,b+1});
        }
    }

    Mesh makeFan(glm::vec3 shirt, bool duck = false)
    {
        std::vector<Vertex> v; std::vector<unsigned int> ix;
        const glm::vec3 feather = duck ? glm::vec3(0.25f,0.16f,0.30f) : glm::vec3(0.91f,0.83f,0.67f);
        const glm::vec3 beak = duck ? glm::vec3(0.2f,1.0f,0.2f) : glm::vec3(0.95f,0.40f,0.06f);
        const glm::vec3 dark(0.06f,0.04f,0.03f);
        addSphere(v,ix,{0,0.48f,0},{0.24f,0.34f,0.19f},shirt);
        addSphere(v,ix,{0,0.94f,0},{0.19f,0.20f,0.18f},feather);
        // A broad flattened bill makes selected spectators read as ducks from the stands.
        addSphere(v,ix,{0,0.84f,0.18f},duck ? glm::vec3(0.16f,0.055f,0.12f) : glm::vec3(0.12f,0.055f,0.06f),beak);
        for(float side : {-1.0f,1.0f})
        {
            addSphere(v,ix,{side*0.24f,0.68f,0},{0.075f,0.29f,0.08f},feather);
            addSphere(v,ix,{side*0.082f,0.96f,0.155f},{0.025f,0.035f,0.022f},dark);
            addSphere(v,ix,{side*0.10f,0.08f,0.04f},{0.055f,0.10f,0.055f},glm::vec3(0.95f,0.40f,0.06f));
        }
        // Raised tapered wings read as cheering arms from the race camera.
        addSphere(v,ix,{-0.29f,0.96f,0},{0.075f,0.25f,0.07f},feather);
        addSphere(v,ix,{ 0.29f,0.96f,0},{0.075f,0.25f,0.07f},feather);
        return Mesh(v,ix);
    }
}

RaceFans::RaceFans()
{
    // Preserve the chicken crowd variants and add matching duck variants for selected seats.
    fanMeshes.emplace_back(makeFan({0.23f,0.48f,0.77f}));
    fanMeshes.emplace_back(makeFan({0.79f,0.28f,0.16f}));
    fanMeshes.emplace_back(makeFan({0.91f,0.69f,0.20f}));
    fanMeshes.emplace_back(makeFan({0.23f,0.48f,0.77f}, true));
    fanMeshes.emplace_back(makeFan({0.79f,0.28f,0.16f}, true));
}

void RaceFans::draw(GLuint program,float elapsedTime) const
{
    const GLint location=glGetUniformLocation(program,"model");
    int index=0;
    // Opposing stands sit outside each racing lane with a clear safety buffer.
    for(int sideIndex=0;sideIndex<2;++sideIndex)
    {
        const float side=sideIndex==0 ? -1.0f : 1.0f;
        for(int row=0;row<3;++row)
        {
            const float x=side*(13.8f+row*0.8f);
            const float benchHeight=0.55f+row*0.30f;
            for(int seat=0;seat<7;++seat)
            {
                const float z=-20.0f+seat*2.0f;
                // Staggered bounces and leans make both cheering stands lively.
                const float phase=elapsedTime*5.0f+index*0.7f;
                const float sway=0.065f*std::sin(phase);
                const float bounce=0.05f*std::abs(std::sin(phase));
                glm::mat4 model(1.0f);
                model=glm::translate(model,glm::vec3(x,benchHeight+bounce,z));
                model=glm::rotate(model,sideIndex==0 ? glm::half_pi<float>() : -glm::half_pi<float>(),glm::vec3(0,1,0));
                model=glm::rotate(model,sway,glm::vec3(0,0,1));
                model=glm::scale(model,glm::vec3(0.57f));
                glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(model));
                // Blue supporters occupy the inner chicken side; red supporters back the duck lane.
                // Replace twelve chicken spectators with ducks: two evenly spaced seats in each row.
                const bool duckSpectator = seat == 1 || seat == 5;
                const size_t teamMesh = (sideIndex == 0 ? 0u : 1u) + (duckSpectator ? 3u : 0u);
                fanMeshes[teamMesh].draw();
                ++index;
            }
        }
    }
}
