#include "objects/HatchingEgg.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <vector>
#include <glm/gtc/constants.hpp>
namespace
{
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
                v.push_back({p,shell,normal});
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
    :nestMesh(createNest()),lowerShell(createShell(false)),upperShell(createShell(true)),position(p),hatchProgress(0.0f){}

void HatchingEgg::setHatchProgress(float value)
{
    hatchProgress=std::clamp(value,0.0f,2.0f);
}

void HatchingEgg::draw(GLuint program) const
{
    if(hatchProgress>=1.8f) return;
    const GLint location=glGetUniformLocation(program,"model");
    const glm::mat4 base=glm::translate(glm::mat4(1.0f),position);
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(base));
    nestMesh.draw();
    // Leave both broken halves low in the straw; they slide away as the chick exits.
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(base));
    lowerShell.draw();

    const float opening=std::min(hatchProgress,1.0f);
    glm::mat4 cap=glm::translate(glm::mat4(1.0f),position);
    cap=glm::translate(cap,glm::vec3(0.38f*opening,-0.06f*opening,-0.18f*opening));
    cap=glm::rotate(cap,-0.95f*opening,glm::vec3(1.0f,0.0f,0.0f));
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(cap));
    upperShell.draw();
}
