// Execute an expression or a scene script and report a numeric VM global.
// [TESTED: 2026-12-06 · scene constants and controls in Win32 and Chromium · testcases/reports/2026-12-06_port_wasm.md]
#include <memory>
#include "lua-compat.h"
#include "Script/lua.h"

namespace {
int printMessage(lua_State* lua)
{
    const char* message = lua_tostring(lua, 1);
    if (message) std::puts(message);
    return 0;
}

int loadScript(lua_State* lua, const char* path)
{
    CFileStream file;
    CMemoryStream bytes;
    file.OpenRead(path);
    bytes.WriteFrom(file);
    return lua_dobuffer(lua, reinterpret_cast<const char*>(bytes.GetBuffer()), bytes.GetSize(), path);
}
}

int main(int argc, char** argv)
{
    const bool fromFile = argc == 4 && std::strcmp(argv[1], "--file") == 0;
    if (argc != 2 && !fromFile) return 1;

    std::unique_ptr<lua_State, decltype(&lua_close)> state(lua_open(0), lua_close);
    if (!state) return 1;

    lua_State* lua = state.get();
    int status;
    try {
        if (fromFile) lua_register(lua, "out", printMessage);
        status = fromFile ? loadScript(lua, argv[2]) : lua_dostring(lua, argv[1]);
    } catch (const SFileIOError&) {
        std::fputs("cannot read script\n", stderr);
        return 2;
    }
    if (status != 0) {
        std::fprintf(stderr, "%s status=%d detail=%s\n", LUA_VERSION, status, NScript::luaLastError.szError.c_str());
        return status;
    }

    lua_executeThreads(lua);
    lua_getglobal(lua, fromFile ? argv[3] : "kr_probe_result");
    if (lua_type(lua, -1) != LUA_TNUMBER) return 1;

    std::printf("%s value=%g\n", LUA_VERSION, lua_tonumber(lua, -1));
}
