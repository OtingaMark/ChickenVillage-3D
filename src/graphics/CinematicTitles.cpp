#include "graphics/CinematicTitles.h"

#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <map>
#include <string>
#include <vector>

namespace
{
    // A compact 5x7 bitmap alphabet keeps title cards independent of external fonts.
    const std::map<char,std::string> glyphs={
        {'A',"01110/10001/10001/11111/10001/10001/10001"},
        {'B',"11110/10001/10001/11110/10001/10001/11110"},
        {'C',"01111/10000/10000/10000/10000/10000/01111"},
        {'D',"11110/10001/10001/10001/10001/10001/11110"},
        {'E',"11111/10000/10000/11110/10000/10000/11111"},
        {'F',"11111/10000/10000/11110/10000/10000/10000"},
        {'G',"01111/10000/10000/10111/10001/10001/01111"},
        {'H',"10001/10001/10001/11111/10001/10001/10001"},
        {'I',"11111/00100/00100/00100/00100/00100/11111"},
        {'J',"00111/00010/00010/00010/10010/10010/01100"},
        {'K',"10001/10010/10100/11000/10100/10010/10001"},
        {'L',"10000/10000/10000/10000/10000/10000/11111"},
        {'M',"10001/11011/10101/10101/10001/10001/10001"},
        {'N',"10001/11001/11001/10101/10011/10011/10001"},
        {'O',"01110/10001/10001/10001/10001/10001/01110"},
        {'P',"11110/10001/10001/11110/10000/10000/10000"},
        {'Q',"01110/10001/10001/10001/10101/10010/01101"},
        {'R',"11110/10001/10001/11110/10100/10010/10001"},
        {'S',"01111/10000/10000/01110/00001/00001/11110"},
        {'T',"11111/00100/00100/00100/00100/00100/00100"},
        {'U',"10001/10001/10001/10001/10001/10001/01110"},
        {'V',"10001/10001/10001/10001/10001/01010/00100"},
        {'W',"10001/10001/10001/10101/10101/10101/01010"},
        {'X',"10001/10001/01010/00100/01010/10001/10001"},
        {'Y',"10001/10001/01010/00100/00100/00100/00100"},
        {'Z',"11111/00001/00010/00100/01000/10000/11111"},
        {'.',"00000/00000/00000/00000/00000/00110/00110"},
        {',',"00000/00000/00000/00000/00110/00110/00100"},
        {'\'',"00100/00100/00000/00000/00000/00000/00000"},
        {'!',"00100/00100/00100/00100/00100/00000/00100"},
        {':',"00000/00110/00110/00000/00110/00110/00000"},
        {'-',"00000/00000/00000/11111/00000/00000/00000"}
    };

    void addPixel(std::vector<Vertex>& vertices,std::vector<unsigned int>& indices,
                  float x,float y,float size,const glm::vec3& color,float z)
    {
        const unsigned int first=static_cast<unsigned int>(vertices.size());
        const glm::vec3 normal(0,0,1);
        vertices.push_back({{x,y,z},color,normal});
        vertices.push_back({{x+size,y,z},color,normal});
        vertices.push_back({{x+size,y+size,z},color,normal});
        vertices.push_back({{x,y+size,z},color,normal});
        indices.insert(indices.end(),{first,first+1,first+2,first,first+2,first+3});
    }

    void addLine(std::vector<Vertex>& vertices,std::vector<unsigned int>& indices,
                 const std::string& line,float centerY,float cell,
                 const glm::vec3& color)
    {
        const float advance=cell*6.0f;
        const float lineWidth=line.empty() ? 0.0f : advance*line.size()-cell;
        const float startX=-lineWidth*0.5f;
        const float startY=centerY-cell*3.5f;
        const glm::vec3 shadow(0.025f,0.018f,0.012f);

        // Draw a tiny dark offset first so each block letter stays readable over scenery.
        for(size_t i=0;i<line.size();++i)
        {
            const auto glyph=glyphs.find(line[i]);
            if(glyph==glyphs.end()) continue;
            int row=0,column=0;
            for(char bit:glyph->second)
            {
                if(bit=='/') { ++row; column=0; continue; }
                if(bit=='1')
                    addPixel(vertices,indices,startX+i*advance+column*cell+0.003f,
                             startY+(6-row)*cell-0.003f,cell,shadow,0.0f);
                ++column;
            }
        }
        for(size_t i=0;i<line.size();++i)
        {
            const auto glyph=glyphs.find(line[i]);
            if(glyph==glyphs.end()) continue;
            int row=0,column=0;
            for(char bit:glyph->second)
            {
                if(bit=='/') { ++row; column=0; continue; }
                if(bit=='1')
                    addPixel(vertices,indices,startX+i*advance+column*cell,
                             startY+(6-row)*cell,cell,color,0.01f);
                ++column;
            }
        }
    }

    Mesh makeCard(const std::vector<std::string>& lines)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        const float centerY=lines.size()==2 ? 0.08f : (lines.size()==3 ? 0.23f : 0.16f);
        const float lineGap=lines.size()==4 ? 0.15f : (lines.size()==3 ? 0.18f : 0.19f);
        for(size_t i=0;i<lines.size();++i)
        {
            const float cell=i==0 ? 0.0105f : (lines.size()==4 ? 0.0044f : 0.0048f);
            const glm::vec3 color=i==0 ? glm::vec3(1.0f,0.78f,0.32f) : glm::vec3(0.98f,0.92f,0.76f);
            addLine(vertices,indices,lines[i],centerY-static_cast<float>(i)*lineGap,cell,color);
        }
        return Mesh(vertices,indices);
    }
}

CinematicTitles::CinematicTitles()
{
    titleMeshes.emplace_back(makeCard({"CHICKEN VILLAGE","A LITTLE VILLAGE.","A BIG ADVENTURE."}));
    titleMeshes.emplace_back(makeCard({"MONTHS LATER...","THE CHICK GROWS INTO A CHAMPION"}));
    titleMeshes.emplace_back(makeCard({"TEN YEARS.","TEN CONSECUTIVE VICTORIES.","BUT THIS YEAR...","THINGS WILL BE DIFFERENT."}));
    titleMeshes.emplace_back(makeCard({"THE CHAMPIONS HAVE NEVER BEEN DEFEATED.","UNTIL NOW."}));
    titleMeshes.emplace_back(makeCard({"THE STREAK IS OVER.","A NEW CHAMPION HAS RISEN.","CHICKEN VILLAGE","THE LITTLE CHICK'S FIRST VICTORY."}));
    titleMeshes.emplace_back(makeCard({"RACE DAY...","A TEN-YEAR STREAK IS ON THE LINE"}));
}

void CinematicTitles::draw(Shader& shader,int card,float opacity) const
{
    if(card<0 || card>=static_cast<int>(titleMeshes.size()) || opacity<=0.001f) return;

    const GLboolean depthWasEnabled=glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_DEPTH_TEST);
    shader.use();
    // A small scale-up makes each card enter with a restrained cinematic emphasis.
    const float titleScale=0.94f+0.06f*opacity;
    shader.setMat4("model",glm::scale(glm::mat4(1.0f),glm::vec3(titleScale)));
    shader.setMat4("view",glm::mat4(1.0f));
    shader.setMat4("projection",glm::mat4(1.0f));
    shader.setVec3("viewPos",glm::vec3(0.0f,0.0f,4.0f));
    shader.setVec3("lightPos",glm::vec3(0.0f,0.0f,4.0f));
    shader.setVec3("lightColor",glm::vec3(1.0f));
    shader.setFloat("ambientStrength",0.65f);
    shader.setFloat("specularStrength",0.0f);
    shader.setFloat("featherWetness",0.0f);
    shader.setFloat("objectOpacity",opacity);
    titleMeshes[static_cast<size_t>(card)].draw();

    // Restore scene-light settings before the next frame's normal 3D rendering.
    shader.setVec3("lightColor",glm::vec3(1.0f,0.98f,0.92f));
    shader.setFloat("ambientStrength",0.48f);
    shader.setFloat("specularStrength",0.18f);
    shader.setFloat("shininess",32.0f);
    shader.setFloat("objectOpacity",1.0f);
    if(depthWasEnabled) glEnable(GL_DEPTH_TEST);
}
