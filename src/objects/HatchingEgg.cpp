#include "objects/HatchingEgg.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <vector>
#include <glm/gtc/constants.hpp>
namespace
{
    glm::vec3 shellPoint(float theta,float phi)
    {
        // A cosine-weighted radius makes the lower egg broader than its crown.
        const float radius=0.42f*std::sin(theta)*(1.0f-0.20f*std::cos(theta));
        const glm::vec3 point(radius*std::cos(phi),0.58f*std::cos(theta),radius*std::sin(phi));
        const glm::vec3 normal=glm::normalize(glm::vec3(point.x/0.42f,point.y/0.58f,point.z/0.42f));
        return point+normal*0.004f;
    }

    std::vector<Mesh> createCrackSegments()
    {
        std::vector<Mesh> segments;
        // Three small pips branch down from the egg's jagged equator.
        for(float centerPhi:{4.15f,4.71f,5.27f})
        {
            const float seam=glm::half_pi<float>()+0.12f*std::sin(centerPhi*7.0f);
            constexpr int pieces=7;
            for(int piece=0;piece<pieces;++piece)
            {
                const float theta0=seam+0.035f+0.11f*piece;
                const float theta1=theta0+0.115f;
                const float phi0=centerPhi+0.035f*std::sin(piece*2.2f);
                const float phi1=centerPhi+0.035f*std::sin((piece+1)*2.2f);
                constexpr float halfWidth=0.010f;
                const glm::vec3 a=shellPoint(theta0,phi0-halfWidth);
                const glm::vec3 b=shellPoint(theta0,phi0+halfWidth);
                const glm::vec3 c=shellPoint(theta1,phi1+halfWidth);
                const glm::vec3 d=shellPoint(theta1,phi1-halfWidth);
                std::vector<Vertex> vertices={
                    {a,{0.31f,0.24f,0.13f},{0,0,-1}},
                    {b,{0.31f,0.24f,0.13f},{0,0,-1}},
                    {c,{0.31f,0.24f,0.13f},{0,0,-1}},
                    {d,{0.31f,0.24f,0.13f},{0,0,-1}}
                };
                segments.emplace_back(vertices,std::vector<unsigned int>{0,1,2,0,2,3});
            }
        }
        return segments;
    }

    Mesh createNest()
    {
        std::vector<Vertex> v; std::vector<unsigned int> ix;
        const glm::vec3 colors[]={{0.42f,0.25f,0.10f},{0.59f,0.36f,0.14f},{0.72f,0.49f,0.22f}};
        // Short crossed straw strokes make the egg read as a ground nest, not house trim.
        for(int i=0;i<36;++i)
        {
            const float a=glm::two_pi<float>()*i/36.0f;
            const float r=0.46f+0.04f*std::sin(i*2.3f);
            const glm::vec3 center(r*std::cos(a),-0.54f,r*std::sin(a));
            const glm::vec3 tangent(-std::sin(a),0.0f,std::cos(a));
            const glm::vec3 side(std::cos(a),0.0f,std::sin(a));
            const glm::vec3 p0=center-tangent*0.12f-side*0.025f;
            const glm::vec3 p1=center+tangent*0.12f-side*0.025f;
            const glm::vec3 p2=center+tangent*0.12f+side*0.025f;
            const glm::vec3 p3=center-tangent*0.12f+side*0.025f;
            const unsigned int n=static_cast<unsigned int>(v.size());
            const glm::vec3 color=colors[i%3];
            for(const glm::vec3& p:{p0,p1,p2,p3}) v.push_back({p,color,{0,1,0}});
            ix.insert(ix.end(),{n,n+1,n+2,n,n+2,n+3});
        }
        return Mesh(v,ix);
    }

    Mesh createShell(bool upper)
    {
        std::vector<Vertex> v; std::vector<unsigned int> ix;
        constexpr int rings=10,slices=32;
        const glm::vec3 shell(0.91f,0.84f,0.65f);
        for(int r=0;r<=rings;++r)
        {
            for(int s=0;s<=slices;++s)
            {
                const float phi=glm::two_pi<float>()*s/slices;
                // The jagged boundary makes a zig-zag crack visible before the top lifts.
                const float seam=glm::half_pi<float>()+0.12f*std::sin(phi*7.0f);
                const float theta=upper
                    ? seam*(static_cast<float>(r)/rings)
                    : seam+(glm::pi<float>()-seam)*(static_cast<float>(r)/rings);
                const float y=0.58f*std::cos(theta);
                const float radius=0.42f*std::sin(theta)*(1.0f-0.20f*std::cos(theta));
                const glm::vec3 p(radius*std::cos(phi),y,radius*std::sin(phi));
                const glm::vec3 normal=glm::normalize(glm::vec3(p.x/0.42f,p.y/0.58f,p.z/0.42f));
                const float grain=0.975f+0.025f*std::sin(phi*13.0f+theta*19.0f)*std::sin(phi*7.0f-theta*11.0f);
                v.push_back({p,shell*grain,normal});
            }
        }
        for(int r=0;r<rings;++r) for(int s=0;s<slices;++s)
        {
            const unsigned int a=r*(slices+1)+s,b=a+slices+1;
            ix.insert(ix.end(),{a,b,a+1,a+1,b,b+1});
        }
        return Mesh(v,ix);
    }
}
HatchingEgg::HatchingEgg(const glm::vec3& p)
    :nestMesh(createNest()),lowerShell(createShell(false)),upperShell(createShell(true)),
     lowerCrackSegments(createCrackSegments()),position(p),hatchProgress(0.0f),crackProgress(0.0f),
     rockAmount(0.0f),rollAngle(0.0f),visible(true){}

void HatchingEgg::setVisible(bool value)
{
    visible=value;
}

void HatchingEgg::setHatchProgress(float value)
{
    hatchProgress=std::clamp(value,0.0f,1.0f);
}

void HatchingEgg::setCrackProgress(float value)
{
    crackProgress=std::clamp(value,0.0f,1.0f);
}

void HatchingEgg::setRockAmount(float radians)
{
    rockAmount=std::clamp(radians,-0.08f,0.08f);
}

void HatchingEgg::setRollAngle(float radians)
{
    rollAngle=std::clamp(radians,-glm::half_pi<float>(),glm::half_pi<float>());
}

void HatchingEgg::draw(GLuint program) const
{
    const GLint location=glGetUniformLocation(program,"model");
    const glm::mat4 nest=glm::translate(glm::mat4(1.0f),position);
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(nest));
    nestMesh.draw();
    if (!visible) return;
    // Rock only the shell around its lower rim so the straw stays planted.
    // As the egg rolls, lower its center by the change in vertical radius so it
    // stays supported by the nest instead of hovering above it.
    const float verticalRadius=std::sqrt(0.58f*0.58f*std::cos(rollAngle)*std::cos(rollAngle)
                                         +0.42f*0.42f*std::sin(rollAngle)*std::sin(rollAngle));
    const float centerDrop=0.58f-verticalRadius;
    glm::mat4 base=glm::translate(glm::mat4(1.0f),position+glm::vec3(0.0f,-centerDrop,0.0f));
    base=glm::rotate(base,rollAngle,glm::vec3(1.0f,0.0f,0.0f));
    base=glm::translate(base,glm::vec3(0.0f,-0.52f,0.0f));
    base=glm::rotate(base,rockAmount,glm::vec3(0.0f,0.0f,1.0f));
    base=glm::translate(base,glm::vec3(0.0f,0.52f,0.0f));
    // Keep the broken base in the nest as a visible hatch-day prop.
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(base));
    lowerShell.draw();

    const size_t visibleCracks=static_cast<size_t>(std::ceil(crackProgress*lowerCrackSegments.size()));
    for(size_t i=0;i<visibleCracks;++i)
    {
        glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(base));
        lowerCrackSegments[i].draw();
    }

    const float opening=std::min(hatchProgress,1.0f);
    glm::mat4 cap=base;
    // Roll the cap clear of the exit and lower it to the nest so it settles beside
    // the lower shell instead of hovering above the newly hatched chick.
    cap=glm::translate(cap,glm::vec3(0.0f,0.80f*opening,-0.25f*opening));
    cap=glm::rotate(cap,-1.05f*opening,glm::vec3(1.0f,0.0f,0.0f));
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(cap));
    upperShell.draw();
}
