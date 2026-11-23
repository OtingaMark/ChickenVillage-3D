#include "objects/ChampionshipBoard.h"

// Combines the timber frame, trophy silhouette and pixel-block championship lettering.

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <map>
#include <string>
#include <vector>

namespace
{
    void quad(std::vector<Vertex>& v, std::vector<unsigned int>& ix,
              glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
              glm::vec3 color)
    {
        const unsigned int n = static_cast<unsigned int>(v.size());
        v.push_back({a,color}); v.push_back({b,color});
        v.push_back({c,color}); v.push_back({d,color});
        ix.insert(ix.end(), {n,n+1,n+2,n,n+2,n+3});
    }

    void box(std::vector<Vertex>& v, std::vector<unsigned int>& ix,
             float x0,float y0,float z0,float x1,float y1,float z1,glm::vec3 c)
    {
        quad(v,ix,{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},c);
        quad(v,ix,{x1,y0,z0},{x0,y0,z0},{x0,y1,z0},{x1,y1,z0},c);
        quad(v,ix,{x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},c);
        quad(v,ix,{x1,y0,z1},{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},c);
        quad(v,ix,{x0,y1,z1},{x1,y1,z1},{x1,y1,z0},{x0,y1,z0},c);
        quad(v,ix,{x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},c);
    }

    const std::map<char, std::string> font = {
        {'A',"01110/10001/10001/11111/10001/10001/10001"}, {'C',"01111/10000/10000/10000/10000/10000/01111"},
        {'D',"11110/10001/10001/10001/10001/10001/11110"}, {'E',"11111/10000/10000/11110/10000/10000/11111"},
        {'G',"01111/10000/10000/10111/10001/10001/01111"}, {'H',"10001/10001/10001/11111/10001/10001/10001"},
        {'I',"11111/00100/00100/00100/00100/00100/11111"}, {'L',"10000/10000/10000/10000/10000/10000/11111"},
        {'M',"10001/11011/10101/10101/10001/10001/10001"}, {'N',"10001/11001/11001/10101/10011/10011/10001"},
        {'O',"01110/10001/10001/10001/10001/10001/01110"}, {'P',"11110/10001/10001/11110/10000/10000/10000"},
        {'R',"11110/10001/10001/11110/10100/10010/10001"}, {'S',"01111/10000/10000/01110/00001/00001/11110"},
        {'U',"10001/10001/10001/10001/10001/10001/01110"}, {'V',"10001/10001/10001/10001/10001/01010/00100"},
        {'T',"11111/00100/00100/00100/00100/00100/00100"}, {'W',"10001/10001/10001/10101/10101/10101/01010"},
        {'K',"10001/10010/10100/11000/10100/10010/10001"},
        {'Y',"10001/10001/01010/00100/00100/00100/00100"}, {'0',"01110/10001/10011/10101/11001/10001/01110"},
        {'1',"00100/01100/00100/00100/00100/00100/01110"}, {'2',"01110/10001/00001/00010/00100/01000/11111"},
        {'3',"11110/00001/00001/01110/00001/00001/11110"}, {'4',"00010/00110/01010/10010/11111/00010/00010"},
        {'5',"11111/10000/10000/11110/00001/00001/11110"}, {'6',"01110/10000/10000/11110/10001/10001/01110"},
        {'7',"11111/00001/00010/00100/01000/01000/01000"}, {'8',"01110/10001/10001/01110/10001/10001/01110"},
        {'9',"01110/10001/10001/01111/00001/00001/01110"},
        {'.',"00000/00000/00000/00000/00000/00110/00110"},
        {'!',"00100/00100/00100/00100/00100/00000/00100"}
    };

    void text(std::vector<Vertex>& v, std::vector<unsigned int>& ix,
              const std::string& s, float x, float y, float cell, glm::vec3 color)
    {
        const float advance = cell * 6.0f;
        for (size_t i=0; i<s.size(); ++i)
        {
            auto it=font.find(s[i]);
            if (it==font.end()) continue;
            int row=0, col=0;
            for (char bit : it->second)
            {
                if (bit=='/') { ++row; col=0; continue; }
                if (bit=='1')
                    box(v,ix,x+i*advance+col*cell,y+(6-row)*cell,0.16f,
                        x+i*advance+(col+1)*cell,y+(7-row)*cell,0.20f,color);
                ++col;
            }
        }
    }

    Mesh makeBoard()
    {
        std::vector<Vertex> v; std::vector<unsigned int> ix;
        const glm::vec3 wood(0.30f,0.13f,0.055f), gold(0.94f,0.69f,0.16f);
        const glm::vec3 ink(0.12f,0.075f,0.035f), cream(0.98f,0.84f,0.48f);
        // Deep timber frame and inset dark writing surface.
        box(v,ix,-4.3f,0.45f,-0.22f,4.3f,6.35f,0.12f,wood);
        box(v,ix,-3.72f,0.0f,-0.20f,-3.42f,0.58f,0.12f,wood);
        box(v,ix,3.42f,0.0f,-0.20f,3.72f,0.58f,0.12f,wood);
        box(v,ix,-3.95f,0.80f,0.125f,3.95f,5.92f,0.15f,{0.80f,0.66f,0.39f});
        box(v,ix,-3.78f,0.98f,0.151f,3.78f,5.75f,0.17f,{0.22f,0.14f,0.07f});
        // Trophy silhouette above the title.
        box(v,ix,-0.24f,6.4f,0.02f,0.24f,6.78f,0.32f,gold);
        box(v,ix,-0.62f,6.67f,0.02f,0.62f,7.15f,0.32f,gold);
        box(v,ix,-0.82f,6.94f,0.02f,-0.55f,7.22f,0.32f,gold);
        box(v,ix,0.55f,6.94f,0.02f,0.82f,7.22f,0.32f,gold);
        box(v,ix,-0.46f,6.36f,0.02f,0.46f,6.45f,0.32f,gold);
        // Prominent engraved heading, ten readable annual entries, and record claim.
        text(v,ix,"ANNUAL VILLAGE",-2.31f,5.20f,0.055f,cream);
        text(v,ix,"RACE CHAMPIONSHIP",-2.81f,4.75f,0.052f,gold);
        text(v,ix,"TEN YEARS OF DUCK DOMINATION",-2.61f,4.38f,0.030f,cream);
        box(v,ix,-3.35f,4.25f,0.17f,3.35f,4.28f,0.20f,gold);
        for(int year=2017; year<=2026; ++year)
        {
            const float y=3.98f-(year-2017)*0.30f;
            text(v,ix,std::to_string(year),-2.88f,y,0.029f,cream);
            // Small gold duck crest: body, head and bill beside every champion.
            box(v,ix,-0.45f,y+0.02f,0.16f,-0.12f,y+0.12f,0.26f,gold);
            box(v,ix,-0.22f,y+0.10f,0.16f,-0.12f,y+0.20f,0.26f,gold);
            box(v,ix,-0.12f,y+0.125f,0.16f,0.02f,y+0.17f,0.26f,{0.92f,0.40f,0.10f});
            text(v,ix,"DUCK CHAMPION",0.32f,y,0.029f,cream);
        }
        box(v,ix,-3.35f,1.13f,0.17f,3.35f,1.16f,0.20f,gold);
        text(v,ix,"10 YEARS. 10 VICTORIES. THE DUCKS RULE THE TRACK!",-1.98f,0.99f,0.014f,gold);
        return Mesh(v,ix);
    }
}

ChampionshipBoard::ChampionshipBoard(const glm::vec3& p) : mesh(makeBoard()), position(p) {}

void ChampionshipBoard::draw(GLuint shaderProgram) const
{
    const glm::mat4 model=glm::translate(glm::mat4(1.0f),position);
    const GLint location=glGetUniformLocation(shaderProgram,"model");
    glUniformMatrix4fv(location,1,GL_FALSE,glm::value_ptr(model));
    mesh.draw();
}
