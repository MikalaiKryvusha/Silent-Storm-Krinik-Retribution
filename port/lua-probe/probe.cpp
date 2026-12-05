// Run an authored script in the staged Lua 4.0 interpreter and report the VM's result.
// [TESTED: 2026-12-06 · executed authored scripts in Win32 and Chromium · testcases/reports/2026-12-06_port_wasm.md]
#include <memory>
#include "lua-compat.h"
#include "Script/lua.h"

int main(int argc, char** argv)
{
    if (argc != 2) return 1;

    std::unique_ptr<lua_State, decltype(&lua_close)> state(lua_open(0), lua_close);
    if (!state) return 1;

    lua_State* lua = state.get();
    const int status = lua_dostring(lua, argv[1]);
    if (status != 0) {
        std::fprintf(stderr, "%s status=%d detail=%s\n", LUA_VERSION, status, NScript::luaLastError.szError.c_str());
        return status;
    }

    lua_executeThreads(lua);
    lua_getglobal(lua, "kr_probe_result");
    if (lua_type(lua, -1) != LUA_TNUMBER) return 1;

    std::printf("%s value=%g\n", LUA_VERSION, lua_tonumber(lua, -1));
}
