#ifndef SCENE3D_H
#define SCENE3D_H

#include <kos.h>
#include <dc/maple/controller.h>
#include <math.h>
#include <KGL/gl.h>
#include <KGL/glu.h>
#include <KGL/glut.h>
#include <dc/sound/sound.h>
#include <dc/sound/sfxmgr.h>
#include <stdint.h>
#include "dms.h"


typedef struct
{
    float x, y, z;
    float angle, speed, scale;
    GLuint texture;
    char name[32];
    char texturePath[32];
    GLfloat VERTEX_ARRAY[4][3];
    GLubyte INDEX_ARRAY[4];
    GLfloat TEXCOORD_ARRAY[8];
    GLfloat NORMAL_ARRAY[4][3];
} Suelo;

typedef struct Object3D
{
    char name[32];
    float x, y, z;
    float scaleX, scaleY, scaleZ;
    float rotX, rotY, rotZ;
    float speed;
    float r, g, b;
    void (*render)(struct Object3D *obj); // puntero a función de render
    DMSModel *model;             // puntero al modelo 3D
    pvr_dr_state_t dr_state;
    GLuint textureID;   
} Object3D;

typedef struct Event
{
    Object3D object;
    bool on;
    void (*event)(struct Event *event);
} Event;

typedef struct
{
    Object3D object;
    Object3D colition;
    float life;
} Player;

typedef struct
{
    Object3D object;
} Character;

typedef struct
{
    Object3D object;
} Enemy;

// Estructura con el estado del escenario 3D
typedef struct
{
    Player player;
    Object3D objects[100];
    Event events[100];
    Character characters[10];
    Enemy enemys[10];
    Suelo suelo;
    float angle, scale;     // Rotación
    float camX, camZ, camY; // Posición de cámara
    char name[32];
} Scene3D;

// Inicializa el escenario 3D
void scene3D_init(Scene3D *scene);

// Libera recursos del escenario 3D
void scene3d_free(Scene3D *scene);

// Actualiza lógica (input, cámara, rotación)
void scene3D_update(Scene3D *scene);

// Dibuja el cubo y el escenario
void scene3d_draw(Scene3D *scene);

extern GLuint glTextureLoadPVR(char *fname, unsigned char isMipMapped, unsigned char glMipMap);

#endif
