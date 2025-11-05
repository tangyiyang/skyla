#include "context_lua_binding.h"

#include "skyla_context.h"

#if (SKYLA_ENABLE_LUA == 1)

NS_SKYLA

static int lskyla_context_get_root(lua_State* L)
{
    context* C = context::C();
    lua_pushlightuserdata(L, C->get_root());
    return 1;
}

static int lskyla_context_get_visible_rect(lua_State* L)
{
    lua_getfield(L, 1, "__cobj");
    context* C = (context*)lua_touserdata(L, -1);

    rect* r = &(C->_visible_rect);
    lua_newtable(L);
    lua_pushnumber(L, r->origin.x);
    lua_setfield(L, -2, "x");
    lua_pushnumber(L, r->origin.y);
    lua_setfield(L, -2, "y");
    lua_pushnumber(L, r->size.width);
    lua_setfield(L, -2, "width");
    lua_pushnumber(L, r->size.height);
    lua_setfield(L, -2, "height");

    return 1;
}

// fps
static int lskyla_context_get_fps(lua_State* L)
{
    context* C = context::C();
    float fps = C->get_fps();
    lua_pushnumber(L, fps);
    return 1;
}

// DC
static int lskyla_context_get_draw_call(lua_State* L)
{
    context* C = context::C();
    uint32_t dc = C->_draw_call;
    lua_pushinteger(L, dc);
    return 1;
}

static int lskyla_context_get_draw_time(lua_State* L)
{
    context* C = context::C();
    uint64_t dt = C->_draw_time_ms;
    lua_pushinteger(L, dt);
    return 1;
}

static int lskyla_context_get_update_time(lua_State* L)
{
    context* C = context::C();
    uint64_t ut = C->_update_time_ms;
    lua_pushinteger(L, ut);
    return 1;
}

int luaopen_skyla_context(lua_State* L)
{
#ifdef luaL_checkversion
    luaL_checkversion(L);
#endif

    luaL_Reg lib[] = {
        { "get_root",         lskyla_context_get_root },
        { "get_visible_rect", lskyla_context_get_visible_rect },
        { "get_fps",          lskyla_context_get_fps },
        { "get_draw_call",    lskyla_context_get_draw_call },
        { "get_draw_time",    lskyla_context_get_draw_time },
        { "get_update_time",  lskyla_context_get_update_time },
        { NULL, NULL },
    };

    luaL_newlib(L, lib);

    return 1;
}

NS_SKYLA_END

#endif
