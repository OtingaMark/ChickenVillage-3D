#include "objects/RaceReferee.h"

// Builds a procedural referee and flag, then animates the signal from elapsed scene time.

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    void addEllipsoid(std::vector<Vertex>& vertices,std::vector<unsigned int>& indices,
                      glm::vec3 centre,glm::vec3 radius,glm::vec3 colour)
    {
        constexpr int rings=10,sectors=14;
        const unsigned int start=static_cast<unsigned int>(vertices.size());
        for(int r=0;r<=rings;++r)
        {
            const float phi=3.14159265f*r/rings;
            for(int s=0;s<=sectors;++s)
            {
                const float theta=6.2831853f*s/sectors;
                const glm::vec3 n(std::sin(phi)*std::cos(theta),std::cos(phi),std::sin(phi)*std::sin(theta));
                vertices.push_back({centre+n*radius,colour,
                    glm::normalize(glm::vec3(n.x/radius.x,n.y/radius.y,n.z/radius.z))});
            }
        }
        for(int r=0;r<rings;++r) for(int s=0;s<sectors;++s)
        {
            const unsigned int a=start+r*(sectors+1)+s,b=a+sectors+1;
            indices.insert(indices.end(),{a,b,a+1,a+1,b,b+1});
        }
    }

    Mesh makeReferee()
    {
        std::vector<Vertex> v; std::vector<unsigned int> ix;
        const glm::vec3 cream(0.93f,0.88f,0.72f),black(0.10f,0.085f,0.07f);
        const glm::vec3 orange(0.94f,0.39f,0.045f),red(0.78f,0.08f,0.045f);
        // A rounded referee bird, striped chest, comb and beak face the start line.
        addEllipsoid(v,ix,{0,0.55f,0},{0.36f,0.43f,0.34f},cream);
        addEllipsoid(v,ix,{0.16f,0.93f,0},{0.27f,0.28f,0.25f},cream);
        addEllipsoid(v,ix,{0.12f,0.99f,0.20f},{0.055f,0.13f,0.04f},red);
        addEllipsoid(v,ix,{0.32f,0.89f,0},{0.18f,0.075f,0.12f},orange);
        for(float side : {-1.0f,1.0f})
        {
            addEllipsoid(v,ix,{0.20f,0.96f,side*0.22f},{0.035f,0.045f,0.025f},black);
            addEllipsoid(v,ix,{side*-0.36f,0.57f,0},{0.055f,0.23f,0.07f},black);
            addEllipsoid(v,ix,{side*0.15f,0.13f,0.04f},{0.055f,0.13f,0.05f},orange);
        }
        // The pole is attached to the referee's left wing, so the signal is legible in wide shots.
        addEllipsoid(v,ix,{-0.52f,1.18f,0},{0.025f,0.78f,0.025f},black);
        return Mesh(v,ix);
    }

    Mesh makeCheckeredFlag()
    {
        std::vector<Vertex> v; std::vector<unsigned int> ix;
        const glm::vec3 white(0.96f,0.95f,0.88f),black(0.07f,0.065f,0.06f);
        constexpr int cells=4;
        for(int y=0;y<cells;++y) for(int x=0;x<cells;++x)
        {
            const glm::vec3 colour=((x+y)%2==0)?white:black;
            const float x0=x*0.17f,y0=y*0.17f;
            const unsigned int a=static_cast<unsigned int>(v.size());
            v.push_back({{x0,y0,0},colour,{0,0,1}});
            v.push_back({{x0+0.17f,y0,0},colour,{0,0,1}});
            v.push_back({{x0+0.17f,y0+0.17f,0},colour,{0,0,1}});
            v.push_back({{x0,y0+0.17f,0},colour,{0,0,1}});
            ix.insert(ix.end(),{a,a+1,a+2,a,a+2,a+3});
        }
        return Mesh(v,ix);
    }
}

RaceReferee::RaceReferee() : birdMesh(makeReferee()),signalFlagMesh(makeCheckeredFlag()) {}

void RaceReferee::draw(GLuint shaderProgram,float elapsedTime) const
{
    const GLint location=glGetUniformLocation(shaderProgram,"model");
    glm::mat4 bird(1.0f);
    bird=glm::translate(bird,glm::vec3(6.0f,0.0f,-14.0f));
    bird=glm::rotate(bird,-glm::half_pi<float>(),glm::vec3(0,1,0));
    bird=glm::scale(bird,glm::vec3(0.78f));
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(bird));
    birdMesh.draw();

    // Wave the flag overhead, then lower it at the gun moment to cue the runners.
    const float lowering=std::clamp((elapsedTime-29.4f)/0.6f,0.0f,1.0f);
    const float wave=0.20f*std::sin(elapsedTime*8.0f)*(1.0f-lowering);
    glm::mat4 flag=glm::translate(bird,glm::vec3(-0.53f,1.52f-0.65f*lowering,0.02f));
    flag=glm::rotate(flag,wave,glm::vec3(0,0,1));
    flag=glm::rotate(flag,glm::half_pi<float>(),glm::vec3(0,1,0));
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(flag));
    signalFlagMesh.draw();
}
