#include <algorithm>
#include <iostream>
#include <memory>
#include <vector>

#include <GLFW/glfw3.h>
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#undef GLAD_GL_IMPLEMENTATION
#include <glm/glm.hpp>

#include "camera.h"
#include "opengl_context.h"
#include "utils.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define ANGLE_TO_RADIAN(x) (float)((x)*M_PI/180.0f)
#define RADIAN_TO_ANGLE(x) (float)((x)*180.0f/M_PI)

#define CIRCLE_SEGMENT 64
#define SECTOR 36
#define STACK 18

#define ROTATE_SPEED 1.0f
#define MOVING_SPEED (ROTATE_SPEED/20.f)

#define SILVER 0.75,0.75,0.75
enum class angle { NONE=0,CLOCKWISE=-1,COUNTERCLOCKWISE=1 };
enum class scalar { NONE=0,MINUS=-1,PLUS=1 };

bool isSpinning=false;
scalar delta_xzpos=scalar::NONE;
angle delta_y_rotate=angle::NONE;
angle delta_spin_rotate=angle::NONE;

float x_rotate=0.0f;
float y_rotate=0.0f;
float spin_rotate=0.0f;
float spin_speed=0.0f;
const float spin_acc=0.012f;
const float spin_damp=0.992f;

float walk_phase=0.0f;
float leg_angle=0.0f;
float arm_angle=0.0f;
const float WALK_SPEED=4.0f;
const float WALK_LEG_AMPL=25.0f;
const float WALK_ARM_AMPL=15.0f;
const float WALK_DAMP=0.85f;

glm::vec3 xzpos(0.0f,0.0f,0.0f);
glm::vec3 forward_vector(0.0f,0.0f,1.0f);

void resizeCallback(GLFWwindow* window,int width,int height)
{
    OpenGLContext::framebufferResizeCallback(window,width,height);
    auto ptr=static_cast<Camera*>(glfwGetWindowUserPointer(window));
    if(ptr)
    {
        ptr->updateProjectionMatrix(OpenGLContext::getAspectRatio());
    }
}

void keyCallback(GLFWwindow* window,int key,int,int action,int)
{
    if(action==GLFW_REPEAT) return;
    if(key==GLFW_KEY_ESCAPE)
    {
        glfwSetWindowShouldClose(window,GLFW_TRUE);
        return;
    }
    if(action==GLFW_PRESS)
    {
        switch(key)
        {
        case GLFW_KEY_UP:
            delta_xzpos=scalar::PLUS;
            break;
        case GLFW_KEY_DOWN:
            delta_xzpos=scalar::MINUS;
            break;
        case GLFW_KEY_LEFT:
            delta_y_rotate=angle::COUNTERCLOCKWISE;
            break;
        case GLFW_KEY_RIGHT:
            delta_y_rotate=angle::CLOCKWISE;
            break;
        case GLFW_KEY_R:
            delta_spin_rotate=angle::NONE;
            break;
        default:
            break;
        }
    }
    else if(action==GLFW_RELEASE)
    {
        switch(key)
        {
        case GLFW_KEY_UP:
        case GLFW_KEY_DOWN:
            delta_xzpos=scalar::NONE;
            break;
        case GLFW_KEY_LEFT:
        case GLFW_KEY_RIGHT:
            delta_y_rotate=angle::NONE;
            break;
        }
    }
}

void initOpenGL()
{
#ifdef __APPLE__
    OpenGLContext::createContext(21,GLFW_OPENGL_ANY_PROFILE);
#else
    OpenGLContext::createContext(43,GLFW_OPENGL_COMPAT_PROFILE);
#endif
    GLFWwindow* window=OpenGLContext::getWindow();
    glfwSetWindowTitle(window,"HW1 - `your student id`");
    glfwSetKeyCallback(window,keyCallback);
    glfwSetFramebufferSizeCallback(window,resizeCallback);
    glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
#ifndef NDEBUG
    OpenGLContext::printSystemInfo();
    OpenGLContext::enableDebugCallback();
#endif
}

void drawUnitCylinder()
{
    glBegin(GL_TRIANGLES);
    for(int i=0;i<CIRCLE_SEGMENT;i++)
    {
        float a1=2*M_PI*i/CIRCLE_SEGMENT;
        float a2=2*M_PI*(i+1)/CIRCLE_SEGMENT;
        float x1=cos(a1),z1=sin(a1);
        float x2=cos(a2),z2=sin(a2);
        glNormal3f(x1,0,z1);
        glVertex3f(x1,0,z1);
        glVertex3f(x1,1,z1);
        glVertex3f(x2,0,z2);
        glNormal3f(x2,0,z2);
        glVertex3f(x2,0,z2);
        glVertex3f(x1,1,z1);
        glVertex3f(x2,1,z2);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0,1,0);
    glVertex3f(0,1,0);
    for(int i=0;i<=CIRCLE_SEGMENT;i++)
        glVertex3f(cos(2*M_PI*i/CIRCLE_SEGMENT),1,sin(2*M_PI*i/CIRCLE_SEGMENT));
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0,-1,0);
    glVertex3f(0,0,0);
    for(int i=0;i<=CIRCLE_SEGMENT;i++)
        glVertex3f(cos(2*M_PI*(CIRCLE_SEGMENT-i)/CIRCLE_SEGMENT),0,sin(2*M_PI*(CIRCLE_SEGMENT-i)/CIRCLE_SEGMENT));
    glEnd();
}

void light()
{
    GLfloat light_specular[]={1.0f,1.0f,1.0f,1.0f};
    GLfloat light_diffuse[]={0.6f,0.6f,0.6f,1.0f};
    GLfloat light_ambient[]={0.4f,0.4f,0.4f,1.0f};
    GLfloat light_position[]={-5.0f,5.0f,8.0f,1.0f};
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT,GL_AMBIENT_AND_DIFFUSE);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,GL_TRUE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0,GL_POSITION,light_position);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,light_diffuse);
    glLightfv(GL_LIGHT0,GL_SPECULAR,light_specular);
    glLightfv(GL_LIGHT0,GL_AMBIENT,light_ambient);
    GLfloat mat_specular[]={1.0f,1.0f,1.0f,1.0f};
    GLfloat mat_shininess=64.0f;
    glMaterialfv(GL_FRONT,GL_SPECULAR,mat_specular);
    glMaterialf(GL_FRONT,GL_SHININESS,mat_shininess);
}

GLuint loadTexture(const char* filename)
{
    int width,height,nrChannels;
    unsigned char* data=stbi_load(filename,&width,&height,&nrChannels,0);
    if(!data)
    {
        std::cerr<<"Failed to load texture: "<<filename<<std::endl;
        return 0;
    }
    GLuint textureID;
    glGenTextures(1,&textureID);
    glBindTexture(GL_TEXTURE_2D,textureID);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    GLenum format=nrChannels==3?GL_RGB:GL_RGBA;
    glTexImage2D(GL_TEXTURE_2D,0,format,width,height,0,format,GL_UNSIGNED_BYTE,data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);
    return textureID;
}

void drawUnitCube()
{
    glBegin(GL_QUADS);
    glNormal3f(0,0,1);
    glVertex3f(-0.5f,-0.5f,0.5f);
    glVertex3f(0.5f,-0.5f,0.5f);
    glVertex3f(0.5f,0.5f,0.5f);
    glVertex3f(-0.5f,0.5f,0.5f);
    glNormal3f(0,0,-1);
    glVertex3f(0.5f,-0.5f,-0.5f);
    glVertex3f(-0.5f,-0.5f,-0.5f);
    glVertex3f(-0.5f,0.5f,-0.5f);
    glVertex3f(0.5f,0.5f,-0.5f);
    glNormal3f(-1,0,0);
    glVertex3f(-0.5f,-0.5f,-0.5f);
    glVertex3f(-0.5f,-0.5f,0.5f);
    glVertex3f(-0.5f,0.5f,0.5f);
    glVertex3f(-0.5f,0.5f,-0.5f);
    glNormal3f(1,0,0);
    glVertex3f(0.5f,-0.5f,0.5f);
    glVertex3f(0.5f,-0.5f,-0.5f);
    glVertex3f(0.5f,0.5f,-0.5f);
    glVertex3f(0.5f,0.5f,0.5f);
    glNormal3f(0,1,0);
    glVertex3f(-0.5f,0.5f,0.5f);
    glVertex3f(0.5f,0.5f,0.5f);
    glVertex3f(0.5f,0.5f,-0.5f);
    glVertex3f(-0.5f,0.5f,-0.5f);
    glNormal3f(0,-1,0);
    glVertex3f(-0.5f,-0.5f,-0.5f);
    glVertex3f(0.5f,-0.5f,-0.5f);
    glVertex3f(0.5f,-0.5f,0.5f);
    glVertex3f(-0.5f,-0.5f,0.5f);
    glEnd();
}

int main()
{
    initOpenGL();
    GLFWwindow* window=OpenGLContext::getWindow();
    Camera camera(glm::vec3(0,5,10));
    camera.initialize(OpenGLContext::getAspectRatio());
    glfwSetWindowUserPointer(window,&camera);
    GLuint groundTex=loadTexture("ground.png");
    while(!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        camera.move(window);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glMatrixMode(GL_PROJECTION);
        glLoadMatrixf(camera.getProjectionMatrix());
        glMatrixMode(GL_MODELVIEW);
        glLoadMatrixf(camera.getViewMatrix());
#ifndef DISABLE_LIGHT
        glClearColor(0.0f,0.0f,0.0f,0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glClearDepth(1.0f);
        light();
#endif
        float moveSign=static_cast<float>(static_cast<int>(delta_xzpos));
        float yawSign=static_cast<float>(static_cast<int>(delta_y_rotate));

        // 先更新旋轉 → 再更新 forward → 再依照 forward 移動
        y_rotate+=ROTATE_SPEED*yawSign;
        forward_vector=glm::normalize(glm::vec3(
            sinf(glm::radians(y_rotate)),   //角色面向哪裡就往哪裡走
            0.0f,
            cosf(glm::radians(y_rotate))
        ));
        xzpos+=forward_vector*(MOVING_SPEED*moveSign);

        if(glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS)
        {
            spin_speed+=spin_acc;
        }
        else
        {
            spin_speed*=spin_damp;
        }
        spin_rotate+=spin_speed;

        if(moveSign!=0.0f)
        {
            walk_phase+=WALK_SPEED;
            float t=walk_phase*0.05f;
            float s=sinf(t);
            leg_angle=WALK_LEG_AMPL*s;
            arm_angle=WALK_ARM_AMPL*(-s);
        }
        else
        {
            leg_angle*=WALK_DAMP;
            arm_angle*=WALK_DAMP;
        }

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,groundTex);
        glPushMatrix();
        glScalef(7,1,7);
        glBegin(GL_TRIANGLE_STRIP);
        glColor3f(1.0f,1.0f,1.0f);
        glNormal3f(0.0f,1.0f,0.0f);
        glTexCoord2f(0.0f,0.0f);
        glVertex3f(-5.0f,0.0f,-5.0f);
        glTexCoord2f(0.0f,5.0f);
        glVertex3f(-5.0f,0.0f,5.0f);
        glTexCoord2f(5.0f,0.0f);
        glVertex3f(5.0f,0.0f,-5.0f);
        glTexCoord2f(5.0f,5.0f);
        glVertex3f(5.0f,0.0f,5.0f);
        glEnd();
        glPopMatrix();
        glDisable(GL_TEXTURE_2D);

//------人物開始---------------------------------
        glPushMatrix();
        glTranslatef(xzpos.x,xzpos.y,xzpos.z);
        glRotatef(y_rotate,0,1,0);

        // 上半身
        glPushMatrix();
        glTranslatef(0.0f,(1.3f+2.5f)*0.5f,0.0f);
        glScalef(1.0f,1.2f,0.5f);
        glColor3f(0.8f,0.8f,0.8f);
        drawUnitCube();
        glPopMatrix();

        // 下半身褲子
        float pants_bottom=0.7f;
        float pants_top=1.3f;
        float pants_height=pants_top-pants_bottom;
        float hole_ratio=1.0f/3.0f;
        float hole_height=pants_height*hole_ratio;
        float upper_height=pants_height-hole_height;

        glPushMatrix();
        glTranslatef(0.0f,pants_top-upper_height/2.0f,0.0f);
        glScalef(1.0f,upper_height,0.55f);
        glColor3f(0.25f,0.25f,0.25f);
        drawUnitCube();
        glPopMatrix();

        float leg_section_height=hole_height;
        float leg_width=0.45f;
        float left_leg_center=-0.275f;
        float right_leg_center=0.275f;

        glPushMatrix();
        glTranslatef(left_leg_center,pants_bottom+leg_section_height/2.0f,0.0f);
        glScalef(leg_width,leg_section_height,0.55f);
        glColor3f(0.25f,0.25f,0.25f);
        drawUnitCube();
        glPopMatrix();

        glPushMatrix();
        glTranslatef(right_leg_center,pants_bottom+leg_section_height/2.0f,0.0f);
        glScalef(leg_width,leg_section_height,0.55f);
        glColor3f(0.25f,0.25f,0.25f);
        drawUnitCube();
        glPopMatrix();

        // 肩膀
        glPushMatrix();
        glTranslatef(0.0f,2.5f-0.1f,0.0f);
        glScalef(1.8f,0.2f,0.5f);
        glColor3f(0.8f,0.8f,0.8f);
        drawUnitCube();
        glPopMatrix();

        // 脖子
        glPushMatrix();
        glTranslatef(0.0f,2.625f,0.0f);
        glScalef(0.3f,0.25f,0.3f);
        glColor3f(1.0f,0.8f,0.6f);
        drawUnitCube();
        glPopMatrix();

        // 頭（4x4x4小方塊）
        glPushMatrix();
        glTranslatef(0.0f,2.75f+0.48f,0.0f);
        {
            const int N=4;
            const float halfSize=0.48f;
            const float fullSize=halfSize*2.0f;
            const float cell=fullSize/N;
            for(int ix=0;ix<N;ix++)
            for(int iy=0;iy<N;iy++)
            for(int iz=0;iz<N;iz++)
            {
                float cx=-halfSize+cell*(ix+0.5f);
                float cy=-halfSize+cell*(iy+0.5f);
                float cz=-halfSize+cell*(iz+0.5f);
                glPushMatrix();
                glTranslatef(cx,cy,cz);
                glScalef(cell,cell,cell);
                glColor3f(1.0f,1.0f,1.0f);
                drawUnitCube();
                glPopMatrix();
            }
        }
        glPopMatrix();

        // 左手
        glPushMatrix();
        glTranslatef(-0.775f, 2.5f, 0.0f);
        glRotatef(arm_angle,1,0,0);

        // 手臂
        glPushMatrix();
        glTranslatef(0.0f, -0.6f, 0.0f);
        glScalef(0.25f, 1.2f, 0.25f);
        glColor3f(0.8f, 0.8f, 0.8f);// 衣服色
        drawUnitCube();
        glPopMatrix();

        // 手
        glPushMatrix();
        glTranslatef(0.0f, -1.2f, 0.0f);
        glScalef(0.40f, 0.40f, 0.40f);
        glColor3f(1.0f, 0.8f, 0.6f); // 皮膚色
        drawUnitCube();
        glPopMatrix();

        glPopMatrix();

        // 右手
        glPushMatrix();
        glTranslatef(0.775f, 2.5f, 0.0f);
        glRotatef(-arm_angle,1,0,0);

        // 手臂
        glPushMatrix();
        glTranslatef(0.0f, -0.6f, 0.0f);
        glScalef(0.25f, 1.2f, 0.25f);
        glColor3f(0.8f, 0.8f, 0.8f);
        drawUnitCube();
        glPopMatrix();

        // 手
        glPushMatrix();
        glTranslatef(0.0f, -1.2f, 0.0f);
        glScalef(0.40f, 0.40f, 0.40f);
        glColor3f(1.0f, 0.8f, 0.6f);
        drawUnitCube();
        glPopMatrix();

        glPopMatrix();

        // 左腳
        glPushMatrix();
        glTranslatef(-0.3f,1.3f,0.0f);
        glRotatef(leg_angle,1,0,0);

        // 腿
        glPushMatrix();
        glTranslatef(0.0f,-0.6f,0.0f);
        glScalef(0.35f,1.2f,0.35f);
        glColor3f(1.0f,0.8f,0.6f);
        drawUnitCube();
        glPopMatrix();

        // 鞋
        glPushMatrix();
        glTranslatef(0.0f,-1.2f,0.2f);
        glScalef(0.50f,0.30f,0.70f);
        glColor3f(0.1f,0.1f,0.1f);
        drawUnitCube();
        glPopMatrix();

        glPopMatrix();

        // 右腳
        glPushMatrix();
        glTranslatef(0.3f,1.3f,0.0f);
        glRotatef(-leg_angle,1,0,0);

        // 腿
        glPushMatrix();
        glTranslatef(0.0f,-0.6f,0.0f);
        glScalef(0.35f,1.2f,0.35f);
        glColor3f(1.0f,0.8f,0.6f);
        drawUnitCube();
        glPopMatrix();

        // 鞋
        glPushMatrix();
        glTranslatef(0.0f,-1.2f,0.2f);
        glScalef(0.50f,0.30f,0.70f);
        glColor3f(0.1f,0.1f,0.1f);
        drawUnitCube();
        glPopMatrix();

        glPopMatrix();
//---------------------------------
        glPopMatrix();
//--------人物結束------------------
#ifdef __APPLE__
        glFlush();
#endif
        glfwSwapBuffers(window);
    }
    return 0;
}