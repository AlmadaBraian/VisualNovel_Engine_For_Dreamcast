#include "lua_engine.h"
#include "scene.h"
#include "audio.h"
#include "sprite.h"
#include "font.h"
#include <stdio.h>
#include <string.h>

#define TEXT_SPEED 50

// static lua_State *L = NULL;

Block textBoxLua = {0.0f, 300.0f, 640.0f, 200.0f};

LuaEngineState lua_state = {0};
LuaScene lua_scene = {0};
LuaCoroutine lua_co = {0};

uint32_t get_ms_time();

// --- FUNCIONES QUE LUA PUEDE LLAMAR ---

int _rename_r(struct _reent *r, const char *old, const char *new)
{
    (void)r; // para evitar warnings si no se usa
    (void)old;
    (void)new;
    return -1; // no implementado
}

// show_text("Marisa", {"Hola", "Mundo"})
int l_show_text(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);

    if (!lua_istable(L, 2))
        return luaL_error(L, "Segundo argumento debe ser tabla");

    int n = lua_rawlen(L, 2);
    const char *lines[n];

    for (int i = 0; i < n; i++)
    {
        lua_rawgeti(L, 2, i + 1);
        lines[i] = lua_tostring(L, -1);
        lua_pop(L, 1);
    }

    lua_scene_set_text(name, lines, n);

    return 0;
}

// add_sprite("marisa", x, y, width, height)
int l_add_sprite(lua_State *L)
{
    const char *name_path = luaL_checkstring(L, 1);
    const char *name = luaL_checkstring(L, 2);
    float x = luaL_checknumber(L, 3);
    float y = luaL_checknumber(L, 4);
    uint32 w = luaL_checknumber(L, 5);
    uint32 h = luaL_checknumber(L, 6);
    int fondo = luaL_checknumber(L, 7);
    float alpha = luaL_checknumber(L, 8);

    Sprite s;
    memset(&s, 0, sizeof(Sprite));
    s.visible = true;
    s.x = x;
    s.y = y;
    s.fondo = fondo;
    strncpy(s.name, name, sizeof(s.name) - 1);
    s.name[sizeof(s.name) - 1] = '\0';

    // Aquí cargás textura según nombre
    s.tex = load_png_texture(name_path, &w, &h, &s.tex_w, &s.tex_h); // ✅
    s.width = s.tex_w;
    s.height = s.tex_h;
    s.scale = 1.0f;
    s.alpha = alpha;

    lua_scene_add_sprite(&s);

    return 0;
}

int l_play_sound(lua_State *L)
{
    const char *path = luaL_checkstring(L, 1);
    printf("[Lua] Reproducir sonido: %s\n", path);
    audio_play_large_sound(path, 0); // función de tu motor
    return 0;
}

int l_show_sprite(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    int x = luaL_checkinteger(L, 2);
    int y = luaL_checkinteger(L, 3);

    // Buscar sprite existente
    for (int i = 0; i < lua_scene.sprite_count; i++)
    {
        if (strcmp(lua_scene.sprites[i].name, name) == 0)
        {
            lua_scene.sprites[i].visible = 1;
            lua_scene.sprites[i].x = x;
            lua_scene.sprites[i].y = y;
            printf("[Lua] Mostrar sprite existente: %s en (%d,%d)\n", name, x, y);
            return 0;
        }
    }

    // Si no existe, crear uno nuevo
    Sprite s;
    memset(&s, 0, sizeof(Sprite));
    s.visible = 1;
    s.x = x;
    s.y = y;
    s.fondo = 0;

    strncpy(s.name, name, sizeof(s.name) - 1);
    s.name[sizeof(s.name) - 1] = '\0';

    s.tex = load_png_texture(name, &s.width, &s.height, &s.tex_w, &s.tex_h);
    s.scale = 1.0f;

    lua_scene_add_sprite(&s);
    printf("[Lua] Sprite creado: %s en (%d,%d)\n", name, x, y);
    return 0;
}

int l_wait(lua_State *L)
{
    int ms = luaL_checkinteger(L, 1);
    lua_pushinteger(L, ms);
    return lua_yield(L, 1); // yield el tiempo a la función que llama lua_resume
}

// --- REGISTRO DE FUNCIONES ---
void lua_register_functions(lua_State *L)
{
    lua_register(L, "show_text", l_show_text);
    lua_register(L, "play_sound", l_play_sound);
    lua_register(L, "add_sprite", l_add_sprite);
    lua_register(L, "show_sprite", l_show_sprite);
    lua_register(L, "lua_finish", l_lua_finish);
    lua_register(L, "wait", l_wait);
}

// --- INICIALIZAR Y CERRAR ---
void lua_engine_init(void)
{
    lua_state.L = luaL_newstate();
    luaL_openlibs(lua_state.L);
    lua_register_functions(lua_state.L);
    lua_state.active = true;

    lua_state.co = lua_newthread((lua_State *)lua_state.L); // crea la coroutine
    lua_state.waiting = 0;
    lua_state.wait_time = 0;
    lua_state.wait_elapsed = 0;

    printf("[Lua] Motor Lua inicializado.\n");
}

void lua_engine_run_coroutine(const char *path)
{
    if (!lua_state.L) lua_engine_init();

    lua_state.co = lua_newthread(lua_state.L); // coroutine única

    if (luaL_loadfile(lua_state.co, path) != LUA_OK)
    {
        printf("Error cargando Lua: %s\n", lua_tostring(lua_state.co, -1));
        lua_state.co = NULL;
        return;
    }

    lua_state.waiting = 0;
    lua_state.wait_elapsed = 0;
    lua_state.wait_time = 0;
}


void lua_engine_shutdown(void)
{
    if (lua_state.L)
    {
        lua_close(lua_state.L);
        lua_state.L = NULL;
        lua_state.active = false;
        printf("[Lua] Motor Lua cerrado.\n");
    }
}

void lua_scene_clear()
{
    // Limpiar texto
    for (int i = 0; i < lua_scene.text_line_count; i++)
    {
        if (lua_scene.text_lines[i])
        {
            free(lua_scene.text_lines[i]);
            lua_scene.text_lines[i] = NULL;
        }
    }
    lua_scene.text_line_count = 0;
    lua_scene.text_line_index = 0;
    lua_scene.chars_displayed = 0;
    lua_scene.character_name[0] = '\0';

    // Limpiar sprites
    lua_scene.sprite_count = 0;
}

// Llamada desde Lua para agregar líneas
void lua_scene_set_text(const char *name, const char **lines, int count)
{
    // 🔸 Solo limpiar el texto, no los sprites
    for (int i = 0; i < lua_scene.text_line_count; i++)
    {
        if (lua_scene.text_lines[i])
        {
            free(lua_scene.text_lines[i]);
            lua_scene.text_lines[i] = NULL;
        }
    }

    lua_scene.text_line_count = 0;
    lua_scene.text_line_index = 0;
    lua_scene.chars_displayed = 0;
    lua_scene.character_name[0] = '\0';

    // Copiar el nuevo texto
    if (name)
        strncpy(lua_scene.character_name, name, sizeof(lua_scene.character_name) - 1);

    if (count > MAX_TEXT_LINES_LUA)
        count = MAX_TEXT_LINES_LUA;

    for (int i = 0; i < count; i++)
        lua_scene.text_lines[i] = strdup(lines[i]);

    lua_scene.text_line_count = count;
    lua_scene.text_line_index = 0;
    lua_scene.chars_displayed = 0;
}

// Llamada desde Lua para agregar un sprite
void lua_scene_add_sprite(Sprite *s)
{
    if (lua_scene.sprite_count >= 16)
        return;

    lua_scene.sprites[lua_scene.sprite_count++] = *s;
}

// --- Render independiente ---
void lua_scene_render()
{
    pvr_list_begin(PVR_LIST_TR_POLY);

    for (int i = 0; i < lua_scene.sprite_count; i++)
    {
        Sprite *s = &lua_scene.sprites[i];
        if (s->visible && s->fondo == 1)
        {
            printf("[DEBUG] sprite agregado: %s pos(%.2f, %.2f) visible=%d tex=%p\n",
                   s->name, s->x, s->y, s->visible, s->tex);
            draw_sprite(s->x, s->y,
                        s->width * s->scale, s->height * s->scale,
                        s->width, s->height,
                        next_pow2(s->tex_w), next_pow2(s->tex_h),
                        s->tex, PVR_LIST_TR_POLY, s->alpha, 0.5f);
        }
    }

    // Personajes (sprites con fondo = 0)
    for (int i = 0; i < lua_scene.sprite_count; i++)
    {
        Sprite *s = &lua_scene.sprites[i];
        printf("[DEBUG] sprite agregado: %s pos(%.2f, %.2f) visible=%d tex=%p\n",
               s->name, s->x, s->y, s->visible, s->tex);
        if (s->visible && s->fondo == 0)
        {
            draw_sprite(s->x, s->y,
                        s->width * s->scale, s->height * s->scale,
                        s->width, s->height,
                        next_pow2(s->tex_w), next_pow2(s->tex_h),
                        s->tex, PVR_LIST_TR_POLY, s->alpha, 1.0f);
        }
    }

    // Caja de texto
    if (draw_text_box)
        draw_block(&textBoxLua, 0x80000000);

    // Línea actual de texto (efecto máquina de escribir)
    if (lua_scene.text_line_index < lua_scene.text_line_count)
    {
        const char *line = lua_scene.text_lines[lua_scene.text_line_index];
        int len = (lua_scene.chars_displayed < strlen(line)) ? lua_scene.chars_displayed : strlen(line);
        char buf[256];
        memcpy(buf, line, len);
        buf[len] = '\0';
        draw_string(20, 340, buf, len, &len, 1.0f);
    }

    // Nombre del personaje
    if (lua_scene.character_name[0] != '\0')
        draw_string(20, 280, lua_scene.character_name, 32, NULL, 1.0f);

    draw_transition();

    pvr_list_finish();
}

// --- Llamada para actualizar máquina de escribir ---
void lua_scene_update(int delta_ms)
{
    if (lua_scene.text_line_index < lua_scene.text_line_count)
    {
        const char *line = lua_scene.text_lines[lua_scene.text_line_index];

        static int text_timer = 0;
        text_timer += delta_ms;

        while (text_timer >= TEXT_SPEED)
        {
            text_timer -= TEXT_SPEED;
            if (lua_scene.chars_displayed < strlen(line))
                lua_scene.chars_displayed++;
            else
            {
                // Pasar a la siguiente línea si hay
                if (lua_scene.text_line_index + 1 < lua_scene.text_line_count)
                {
                    lua_scene.text_line_index++;
                    lua_scene.chars_displayed = 0;
                    line = lua_scene.text_lines[lua_scene.text_line_index];
                }
                else
                {
                    // Toda la línea terminada
                    break;
                }
            }
        }
    }
}

void lua_update(int delta_ms, int input_a)
{
    if (!lua_state.active || !lua_state.co) return;

    if (lua_state.waiting)
    {
        lua_state.wait_elapsed += delta_ms;
        if (lua_state.wait_elapsed >= lua_state.wait_time)
        {
            lua_state.waiting = 0;
            lua_state.wait_elapsed = 0;
        }
        else return;
    }

    int nres;
    int status = lua_resume(lua_state.co, NULL, 0, &nres);

    if (status == LUA_YIELD && nres == 1)
    {
        lua_state.wait_time = lua_tointeger(lua_state.co, -1);
        lua_state.waiting = 1;
        lua_pop(lua_state.co, 1);
    }
    else if (status == LUA_OK)
{
    lua_state.co = NULL; // coroutine terminada
    lua_state.active = 0; // pero seguimos dibujando la escena
    lua_state.finished = 1;
    printf("[Lua] Escena finalizada.\n");
}
    else
    {
        printf("Error en Lua: %s\n", lua_tostring(lua_state.co, -1));
        lua_state.co = NULL;
        lua_state.active = 0;
    }

    lua_scene_update(delta_ms);
}


void lua_render()
{
    if (!lua_state.active && !lua_state.finished)
        return;

    lua_scene_render();
}

// --- EJECUTAR SCRIPT ---
void lua_engine_run(const char *path)
{
    if (!lua_state.L) lua_engine_init();

    printf("[Lua] Ejecutando script: %s\n", path);

    lua_state.co = lua_newthread(lua_state.L);

    if (luaL_loadfile(lua_state.co, path) != LUA_OK)
    {
        printf("Error cargando Lua: %s\n", lua_tostring(lua_state.co, -1));
        lua_state.co = NULL;
        return;
    }

    lua_state.waiting = 0;
    lua_state.wait_elapsed = 0;
    lua_state.wait_time = 0;

    // La coroutine no se ejecuta aquí, se ejecuta en lua_update()
}


int l_lua_finish(lua_State *L)
{
    lua_state.finish_pending = 1;
    lua_state.finish_timer = get_ms_time();
    return 0;
}

void lua_scene_clear_visuals(void)
{
    lua_scene.sprite_count = 0;
}

void lua_scene_clear_text(void)
{
    for (int i = 0; i < lua_scene.text_line_count; i++)
    {
        if (lua_scene.text_lines[i])
        {
            free(lua_scene.text_lines[i]);
            lua_scene.text_lines[i] = NULL;
        }
    }
    lua_scene.text_line_count = 0;
    lua_scene.text_line_index = 0;
    lua_scene.chars_displayed = 0;
    lua_scene.character_name[0] = '\0';
}
