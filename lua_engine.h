#ifndef LUA_ENGINE_H
#define LUA_ENGINE_H

#include <kos.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include "sprite.h"

#define LUA_ENGINE_H
#define MAX_TEXT_LINES_LUA 128
#define MAX_LUA_SPRITES 16

typedef struct
{
    char *text_lines[MAX_TEXT_LINES_LUA];
    int text_line_count;
    int text_line_index;
    int chars_displayed;
    char character_name[32];

    Sprite sprites[MAX_LUA_SPRITES];
    int sprite_count;
} LuaScene;

typedef struct
{
    LuaScene scene;
    int active;
    int delta_ms;
    void *L; // lua_State* lo guardamos aquí
    int finished;
    int finish_pending;
    uint32 finish_timer;
    lua_State *co;    // coroutine de Lua
    int waiting;      // si estamos en pausa por wait()
    int wait_time;    // tiempo a esperar (ms)
    int wait_elapsed; // tiempo acumulado (ms)
} LuaEngineState;

typedef struct
{
    lua_State *co;
    int waiting_ms;
    int elapsed_ms;
} LuaCoroutine;

extern LuaScene lua_scene;
extern LuaEngineState lua_state;

// Inicializa Lua
void lua_engine_init(void);

// Libera recursos Lua
void lua_engine_shutdown(void);

// Ejecuta un script Lua (por ejemplo, "/rd/intro.lua")
void lua_engine_run(const char *path);

// Registra las funciones del motor
void lua_register_functions(lua_State *L);

void lua_scene_clear(void);
void lua_scene_set_text(const char *name, const char **lines, int count);
void lua_scene_add_sprite(Sprite *s);
void lua_scene_update(int delta_ms);
void lua_scene_render(void);

void lua_update(int delta_ms, int input_a);
void lua_render();
int l_lua_finish(lua_State *L);

#endif
