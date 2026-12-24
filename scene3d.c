#include "scene3d.h"
#include <kos.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "dms.h"
#include "pvrtex.h"


/* Variables PVR */
extern pvr_poly_cxt_t cxt;
extern pvr_poly_hdr_t hdr;

#define SCREEN_CENTER_X 320
#define SCREEN_CENTER_Y 240
#define FOV_COTANGENT 1.0f // o el valor que uses para perspectiva
#define DEFAULT_MODEL_SCALE 1.0f

static float camaraZ = -100; // posición inicial del piso
static float camaraX = -2.0f; // posición inicial del piso
#define ANALOG_DEADZONE 10 // tu deadzone actual

float camaraDist = 20.0f;   // distancia al jugador
float camaraY = 2.50f;       // altura relativa
float camaraRotX = 20.0f;   // rotación vertical
float camaraRotY = 0.0f;    // rotación horizontal
float camaraVel = 2.0f;     // velocidad de rotación
float camaraZoomVel = 1.0f; // velocidad de acercar/alejar


void object_init(Object3D *object, const char *filename, const char *name,
                 float x, float y, float z, float speed, float sueloY,
                 float r, float g, float b, void (*callback)(Object3D *object));

/* Vértices del plano */
/*GLfloat VERTEX_ARRAY[4][3] = {
    {-5.0f, 0.0f, 5.0f},
    {5.0f, 0.0f, 5.0f},
    {5.0f, 0.0f, -5.0f},
    {-5.0f, 0.0f, -5.0f}};

/* Normales (hacia arriba) */
/*GLfloat NORMAL_ARRAY[4][3] = {
    {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}};

/* Índices */
/*GLubyte INDEX_ARRAY[4] = {0, 1, 2, 3};

GLfloat TEXCOORD_ARRAY[4 * 2 * 1] = {0, 0,
                                     1, 0,
                                     1, 1,
                                     0, 1};

GLfloat TEXCOORD_ARRAY_LADRILLO[8] = {
    0.0f, 0.0f,
    10.0f, 0.0f,
    10.0f, 10.0f,
    0.0f, 10.0f};*/

/* Rotación */
static float rx = 0.0f;

// Suelo suelo;

void setupModelMatrix(float x_rot, float y_rot, float z_rot, float posX, float posY, float posZ)
{
    mat_identity();

    mat_perspective(SCREEN_CENTER_X,
                    SCREEN_CENTER_Y,
                    FOV_COTANGENT,
                    1.0f,
                    10000.0f);

    mat_translate(posX, posY, -posZ);
    mat_rotate_x(x_rot);
    mat_rotate_y(y_rot);
    mat_rotate_z(z_rot);
    mat_scale(DEFAULT_MODEL_SCALE, DEFAULT_MODEL_SCALE, DEFAULT_MODEL_SCALE);
}

void setupRenderState(pvr_dr_state_t *dr_state, kos_texture_t *texture)
{
    pvr_poly_cxt_t cxt;

    if (texture)
    {
        pvr_poly_cxt_txr(&cxt, PVR_LIST_OP_POLY,
                         texture->fmt,
                         texture->w, texture->h,
                         texture->ptr, PVR_FILTER_BILINEAR);
    }
    else
    {
        pvr_poly_cxt_col(&cxt, PVR_LIST_OP_POLY);
    }

    cxt.gen.culling = PVR_CULLING_CCW;
    cxt.depth.comparison = PVR_DEPTHCMP_GEQUAL;
    cxt.depth.write = PVR_DEPTHWRITE_ENABLE;

    pvr_poly_hdr_t *hdr = (pvr_poly_hdr_t *)pvr_dr_target(*dr_state);
    pvr_poly_compile(hdr, &cxt);
    pvr_dr_commit(hdr);
}

void RenderDMSModel(const DMSModel *model, float rotX, float rotY, float rotZ,
                    float posX, float posY, float posZ, pvr_dr_state_t *dr_state)
{
    if (!model)
        return;

    setupModelMatrix(rotX, rotY, rotZ, posX, posY, posZ);

    for (int m = 0; m < model->meshCount; m++)
    {
        const DMSMesh *mesh = &model->meshes[m];

        kos_texture_t *texture = NULL;
        if (mesh->textureId >= 0 && mesh->textureId < model->textureCount)
        {
            texture = model->textures[mesh->textureId];
        }

        setupRenderState(dr_state, texture);

        int i = 0;
        const DMSVertex *vertexBuffer = model->skeleton ? mesh->animatedVertices : mesh->vertices;

        while (i < mesh->indexCount)
        {
            uint32_t rawIndex = mesh->indices[i];
            int isStrip = (rawIndex & 0x80000000) != 0;
            uint32_t sId = (rawIndex >> 24) & 0x7F;

            if (isStrip)
            {
                // Find strip length
                int stripLength = 0;
                while ((i + stripLength) < mesh->indexCount)
                {
                    rawIndex = mesh->indices[i + stripLength];
                    if (!(rawIndex & 0x80000000) || ((rawIndex >> 24) & 0x7F) != sId)
                        break;
                    stripLength++;
                }

                // Process entire strip at once
                for (int j = 0; j < stripLength; j++)
                {
                    uint32_t idx = mesh->indices[i + j] & 0x00FFFFFF;
                    const DMSVertex *v = &vertexBuffer[idx];

                    pvr_vertex_t *vert = (pvr_vertex_t *)pvr_dr_target(*dr_state);
                    vert->flags = (j == stripLength - 1) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
                    mat_trans_single3_nomod(v->x, v->y, v->z, vert->x, vert->y, vert->z);
                    vert->u = v->u;
                    vert->v = v->v;
                    vert->argb = 0xFFFFFFFF;

                    pvr_dr_commit(vert);
                }

                i += stripLength;
            }
            else
            {
                uint32_t idx1 = mesh->indices[i] & 0x00FFFFFF;
                uint32_t idx2 = mesh->indices[i + 1] & 0x00FFFFFF;
                uint32_t idx3 = mesh->indices[i + 2] & 0x00FFFFFF;

                const DMSVertex *v1 = &vertexBuffer[idx1];
                const DMSVertex *v2 = &vertexBuffer[idx2];
                const DMSVertex *v3 = &vertexBuffer[idx3];

                pvr_vertex_t *vert = (pvr_vertex_t *)pvr_dr_target(*dr_state);
                vert->flags = PVR_CMD_VERTEX;
                mat_trans_single3_nomod(v1->x, v1->y, v1->z, vert->x, vert->y, vert->z);
                vert->u = v1->u;
                vert->v = v1->v;
                vert->argb = 0xFFFFFFFF;
                pvr_dr_commit(vert);

                vert = (pvr_vertex_t *)pvr_dr_target(*dr_state);
                vert->flags = PVR_CMD_VERTEX;
                mat_trans_single3_nomod(v2->x, v2->y, v2->z, vert->x, vert->y, vert->z);
                vert->u = v2->u;
                vert->v = v2->v;
                vert->argb = 0xFFFFFFFF;
                pvr_dr_commit(vert);

                vert = (pvr_vertex_t *)pvr_dr_target(*dr_state);
                vert->flags = PVR_CMD_VERTEX_EOL;
                mat_trans_single3_nomod(v3->x, v3->y, v3->z, vert->x, vert->y, vert->z);
                vert->u = v3->u;
                vert->v = v3->v;
                vert->argb = 0xFFFFFFFF;
                pvr_dr_commit(vert);

                i += 3;
            }
        }
    }
}

void render_dms_object(Object3D *obj)
{
    if (!obj || !obj->model)
        return;
        
    // Rotar -90° sobre X para corregir orientación
    float fixedRotX = obj->rotX - 90.0f;

    setupModelMatrix(obj->rotX, obj->rotY, obj->rotZ, obj->x, obj->y, obj->z);

    RenderDMSModel(obj->model, obj->rotX, obj->rotY, obj->rotZ, obj->x, obj->y, obj->z, &obj->dr_state);
}

void object3D_load_model(Object3D *obj, const char *modelPath, const char *texturePath)
{
    if (!obj)
        return;

    obj->model = LoadDMSModel(modelPath);
    if (!obj->model)
    {
        printf("Error cargando modelo %s\n", modelPath);
        return;
    }else{
        printf("✅ Modelo cargado con %d meshes y %d texturas\n",
           obj->model->meshCount, obj->model->textureCount);
    }

    // glTextureLoadPVR quiere un char* en lugar de const char*
    char texturePathMutable[256];
    snprintf(texturePathMutable, sizeof(texturePathMutable), "%s", texturePath);

    char texturePathF[64];
    sprintf(texturePathF, texturePath);

    dttex_info_t tex_info;
    if (pvrtex_load(texturePathF, &tex_info))
    {
        kos_texture_t *texture = (kos_texture_t *)malloc(sizeof(kos_texture_t));
        texture->ptr = tex_info.ptr;
        texture->w = tex_info.width;
        texture->h = tex_info.height;
        texture->fmt = tex_info.pvrformat;
        obj->model->textures[0] = texture;
        printf("Loaded texture \n");
    }
    else
    {
        printf("Failed to load texture \n");
        obj->model->textures[0] = NULL;
    }

    // obj->render = render_dms_object; // ⚠ fijate que la firma debe coincidir
}

bool checkCollision(Object3D *a, Object3D *b)
{
    float halfA_X = a->scaleX * 0.5f;
    float halfA_Y = a->scaleY * 0.5f;
    float halfA_Z = a->scaleZ * 0.5f;

    float halfB_X = b->scaleX * 0.5f;
    float halfB_Y = b->scaleY * 0.5f;
    float halfB_Z = b->scaleZ * 0.5f;

    return (
        fabs(a->x - b->x) < (halfA_X + halfB_X) &&
        fabs(a->y - b->y) < (halfA_Y + halfB_Y) &&
        fabs(a->z - b->z) < (halfA_Z + halfB_Z));
}

void set_camera_pos(float x, float y, float z)
{
    camaraZ = z; // posición inicial del piso
    camaraX = x; // posición inicial del piso
    camaraY = y;
}

void set_object_pos(Object3D *object, float x, float y, float z, float angle, float scale)
{
    object->x = x;
    object->y = y;
    object->z = z;
}

void suelo_init(Suelo *suelo, char *filename)
{
    suelo->x = 3.99f;
    suelo->y = -21.59f;
    suelo->z = 0.0f;
    suelo->angle = 0.0f;
    suelo->scale = 1.0f;

    GLfloat vertices[4][3] = {
        {-5.0f, 0.0f, 5.0f},
        {5.0f, 0.0f, 5.0f},
        {5.0f, 0.0f, -5.0f},
        {-5.0f, 0.0f, -5.0f}};
    memcpy(suelo->VERTEX_ARRAY, vertices, sizeof(vertices));

    GLubyte indices[4] = {0, 1, 2, 3};
    memcpy(suelo->INDEX_ARRAY, indices, sizeof(indices));

    GLfloat texcoords[8] = {
        0.0f, 0.0f,
        10.0f, 0.0f,
        10.0f, 10.0f,
        0.0f, 10.0f};
    memcpy(suelo->TEXCOORD_ARRAY, texcoords, sizeof(texcoords));

    GLfloat normals[4][3] = {
        {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}};
    memcpy(suelo->NORMAL_ARRAY, normals, sizeof(normals));

    strcpy(suelo->name, "Suelo");
    strcpy(suelo->texturePath, "/cd/png/ladrillo.pvr");
    suelo->texture = glTextureLoadPVR(suelo->texturePath, 0, 0);

    glBindTexture(GL_TEXTURE_2D, suelo->texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); /* usual para suelos */
}

void draw_suelo(Suelo *suelo)
{
    glPushMatrix();
    glTranslatef(suelo->x, suelo->y, suelo->z); // primero posicionar
    glRotatef(suelo->angle, 0.0f, 1.0f, 0.0f);  // luego rotar
    glScalef(10.0f, 1.0f, 10.0f);               // luego escalar

    // dibujar piso
    glBindTexture(GL_TEXTURE_2D, suelo->texture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, suelo->VERTEX_ARRAY);
    glNormalPointer(GL_FLOAT, 0, suelo->NORMAL_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, 0, suelo->TEXCOORD_ARRAY);

    glColor3f(1.0f, 1.0f, 1.0f);
    glDrawElements(GL_QUADS, 4, GL_UNSIGNED_BYTE, suelo->INDEX_ARRAY);

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glPopMatrix();
}

void update_camera(Scene3D *scene)
{
    maple_device_t *cont = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *st = (cont_state_t *)maple_dev_status(cont);

    Object3D *player = &scene->player.object;

    if (!st) return;

    // -------- Zoom (A/B)
    if (st->buttons & CONT_A) camaraDist -= camaraZoomVel;
    if (st->buttons & CONT_B) camaraDist += camaraZoomVel;
    if (camaraDist < 5.0f) camaraDist = 5.0f;   // límite cercano
    if (camaraDist > 50.0f) camaraDist = 50.0f; // límite lejano

    // -------- Rotación (gatillos)
    if (st->buttons & CONT_CAPABILITY_LTRIG) camaraRotY -= camaraVel; // girar horizontal
    if (st->buttons & CONT_CAPABILITY_RTRIG) camaraRotY += camaraVel;

    if (st->buttons & CONT_Z) camaraRotX -= camaraVel; // girar vertical
    if (st->buttons & CONT_Y) camaraRotX += camaraVel;

    // -------- Movimiento con D-pad
    float angleRad = camaraRotY * M_PI / 180.0f;
    float dx = 0, dz = 0;

    if (st->buttons & CONT_DPAD_LEFT)  dx = -1;
    if (st->buttons & CONT_DPAD_RIGHT) dx =  1;
    if (st->buttons & CONT_DPAD_UP)    dz = -1;
    if (st->buttons & CONT_DPAD_DOWN)  dz =  1;

    // Rotamos el vector según la orientación de la cámara
    player->x += (dx * cos(angleRad) - dz * sin(angleRad)) * player->speed;
    player->z += (dx * sin(angleRad) + dz * cos(angleRad)) * player->speed;

    // -------- Calcular posición de la cámara
    float camX = player->x + camaraDist * sin(angleRad) * cos(camaraRotX * M_PI / 180.0f);
    float camY = player->y + camaraDist * sin(camaraRotX * M_PI / 180.0f) + camaraY;
    float camZ = player->z + camaraDist * cos(angleRad) * cos(camaraRotX * M_PI / 180.0f);

    // -------- Aplicar gluLookAt
    glLoadIdentity();
    gluLookAt(camX, camY, camZ,
              player->x, player->y, player->z,
              0.0f, 1.0f, 0.0f);

    printf("Cam: %.2f, %.2f, %.2f | Player: %.2f, %.2f, %.2f\n",
           camX, camY, camZ,
           player->x, player->y, player->z);
}


void scene3D_update(Scene3D *scene)
{
    maple_device_t *cont = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *st = (cont_state_t *)maple_dev_status(cont);
    Object3D *personaje = &scene->player.object;

    // const float CUBO_SPEED = 0.2f; // Velocidad de movimiento del cubo

    /* --- Leer joystick para mover el cubo --- */

    // Leer el joystick izquierdo
    if (st)
    {
        if (abs(st->joyx) > ANALOG_DEADZONE)
            personaje->x += -(st->joyx / 128.0f) * personaje->speed;
        if (abs(st->joyy) > ANALOG_DEADZONE)
            personaje->z += -(st->joyy / 128.0f) * personaje->speed;
    }

    printf("Personaje x:%f\n", personaje->x);
    printf("Personaje z:%f\n", personaje->z);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    /* Cámara */
    /*gluLookAt(camaraX, camaraY, camaraZ,
              0.0f, 0.0f, 0.0f,
              0.0f, 1.0f, 0.0f);*/
    update_camera(scene);


    draw_suelo(&scene->suelo);

    // Object3D personajeR = scene->objects[0];
    //  Renderizado
    int cantidad = sizeof(scene->objects) / sizeof(scene->objects[0]);

    for (int i = 0; i < cantidad; i++)
    {
        Object3D *obj = &scene->objects[i];

        if (checkCollision(&scene->player.object, obj))
        {
            printf("⚠️ Colisión con objeto %s en índice %d\n", obj->name, i);

            // Ejemplo: empujarlo un poco hacia atrás
            // scene->player.x -= -(st->joyx / 128.0f) * scene->player.speed;
            // scene->player.z -= -(st->joyy / 128.0f) * scene->player.speed;

            // O cualquier otra lógica que necesites (sonido, evento, etc.)
            // if (scene->objects[i].event)
            //  scene->objects[i].event(&scene->objects[i]);
        }

        if (scene->objects[i].render)
            scene->objects[i].render(&scene->objects[i]);
    }

    int cantidadev = sizeof(scene->events) / sizeof(scene->events[0]);

    for (int i = 0; i < cantidadev; i++)
    {
        Object3D *event = &scene->events[i].object;

        if (checkCollision(&scene->player.object, event))
        {
            printf("⚠️ Colisión con evento %s en índice %d\n", event->name, i);

            // Ejemplo: empujarlo un poco hacia atrás
            // scene->player.x -= -(st->joyx / 128.0f) * scene->player.speed;
            // scene->player.z -= -(st->joyy / 128.0f) * scene->player.speed;
            if (scene->events[i].event)
                scene->events[i].event(&scene->events[i]);
            // O cualquier otra lógica que necesites (sonido, evento, etc.)
        }

        if (scene->events[i].object.render)
            scene->events[i].object.render(&scene->events[i].object);
    }

    if (scene->player.object.render)
        scene->player.object.render(&scene->player.object);

    printf("Cam: %.2f, %.2f, %.2f | Player: %.2f, %.2f, %.2f\n",
       camaraX, camaraY, camaraZ,
       personaje->x, personaje->y, personaje->z);
    /* IMPORTANTE: usar el swap correcto para KOS/KGL */
    glutSwapBuffers();
}

void eventTest(Event *event)
{
    static bool prevPressed = false; // guarda el estado anterior del botón A

    maple_device_t *cont = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *st = (cont_state_t *)maple_dev_status(cont);

    Object3D *obj = &event->object;

    if (!st)
        return;

    bool currentPressed = st->buttons & CONT_A;

    // Detecta solo cuando se PRESIONA (no mientras se mantiene)
    if (currentPressed && !prevPressed)
    {
        if (!event->on)
        {
            obj->r = 0.0f;
            obj->g = 1.0f;
            obj->b = 0.0f;
            event->on = true;
        }
        else
        {
            obj->r = 0.2f;
            obj->g = 0.5f;
            obj->b = 0.3f;
            event->on = false;
        }
    }

    prevPressed = currentPressed;
}

void renderCube(Object3D *obj)
{
    float r, g, b;
    r = obj->r;
    g = obj->g;
    b = obj->b;
    glPushMatrix();
    glTranslatef(obj->x, obj->y, obj->z);
    glRotatef(obj->rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(obj->rotY, 0.0f, 1.0f, 0.0f);
    glRotatef(obj->rotZ, 0.0f, 0.0f, 1.0f);
    glScalef(obj->scaleX, obj->scaleY, obj->scaleZ);
    glColor3f(r, g, b);

    GLfloat cubeVertices[8][3] = {
        {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f}, {-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f}};
    GLubyte cubeIndices[24] = {
        0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 5, 4,
        2, 3, 7, 6, 1, 2, 6, 5, 0, 3, 7, 4};

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cubeVertices);
    glDrawElements(GL_QUADS, 24, GL_UNSIGNED_BYTE, cubeIndices);
    glDisableClientState(GL_VERTEX_ARRAY);

    glPopMatrix();
}

void event_init(Event *event, Object3D *object, const char *name, float r, float g, float b, float pisoY, void (*callback)(Event *event))
{
    event->event = callback;
    object_init(object, "", "Evento", 0, 0, 0, 0.2f, pisoY, r, g, b, renderCube);
}
void object_init(Object3D *object, const char *filename, const char *name, float x, float y, float z, float speed, float sueloY, float r, float g, float b, void (*callback)(Object3D *object))
{
    strcpy(object->name, name);
    object->x = x;
    object->y = sueloY + 10.0f;
    object->z = z;
    object->scaleX = 10.0f;
    object->scaleY = 10.0f;
    object->scaleZ = 10.0f;
    object->rotX = 0.0f;
    object->rotY = 0.0f;
    object->rotZ = 0.0f;
    object->r = r;
    object->g = g;
    object->b = b;
    object->speed = speed;
    object->render = callback; // tu función de render
}

void scene3D_init(Scene3D *scene)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)vid_mode->width / (float)vid_mode->height, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* Viewport a pantalla completa */
    glViewport(0, 0, vid_mode->width, vid_mode->height);

    /* Habilitar texturas y depth test */
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    /* Fondo de pantalla negro y limpiar buffer */
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    set_camera_pos(-2.0f, 2.5f, -100.0f);

    suelo_init(&scene->suelo, "/cd/png/ladrillo.pvr");

    // character_init(&scene->characters[0], "", "Jugador", true);
    // set_character_pos(&scene->characters[0], 0.0f, 0.0f, 0.0f, 0.0f, 5.0f, 0.2f);

    object_init(&scene->player.object, "", "Jugador", 7.0f, 0, 12.0f, 0.2f, scene->suelo.y, 1.0f, 0.0f, 0.0f, render_dms_object);
    //object3D_load_model(&scene->player.object, "/cd/models/darkseid.dms", "/cd/models/darkseid0.dt");
    scene->player.object.scaleX = scene->player.object.scaleY = scene->player.object.scaleZ = 1.0f;
    object_init(&scene->objects[0], "", "Caja", 40.0f, 0, 0, 0.2f, scene->suelo.y, 0.0f, 0.0f, 1.0f, renderCube);

    event_init(&scene->events[0], &scene->events[0].object, "Evento", 0.2f, 0.5f, 0.3, scene->suelo.y, eventTest);

    // scene->cubo = cubo;

    // object_init(&scene->objects[0], "", "caja");
    // set_object_pos(&scene->objects[0], 0.0f, 0.0f, 0.0f, 0.0f, 10.0f);
}