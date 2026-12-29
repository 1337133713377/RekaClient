#pragma once

#include "ScriptLib.hpp"

#include <Utils/BackgroundTasks.hpp>
#include <Utils/Http.hpp>

class NetworkLib : public ScriptLib {
public:
    void initialize(lua_State* state) override {
        using namespace luabridge;

        getGlobalNamespace(state)
            .beginNamespace("network")
                // The game waits for the answer: scripts should prefer the "Async" functions
                .addFunction("get", [](const std::string& url) -> std::string {
                    return Http::send({.url = url}).body;
                })
                .addFunction("post", [](const std::string& url, const std::string& data) -> std::string {
                    return Http::send({.url = url, .method = "POST", .body = data}).body;
                })
                .addFunction("getAsync", [](const std::string& url, luabridge::LuaRef callback, lua_State* L) {
                    sendAsync(L, {.url = url, .timeoutSeconds = 30}, callback, "network.getAsync");
                })
                .addFunction("postAsync", [](const std::string& url, const std::string& data, luabridge::LuaRef callback, lua_State* L) {
                    sendAsync(L, {.url = url, .method = "POST", .body = data, .timeoutSeconds = 30}, callback, "network.postAsync");
                })
            .endNamespace();
    }

private:
    /// Sends the request in the background, then calls callback(body, status, success) on the thread of the script.
    static void sendAsync(lua_State* L, Http::Request request, const luabridge::LuaRef& callback, const char* functionName) {
        if (!callback.isFunction()) {
            luaL_error(L, "%s: the last argument must be a function", functionName);
            return;
        }

        Script* script = getScriptFromState(L);
        if (!script) return;

        // The registry of Lua keeps the function alive until the answer is there
        callback.push(L);
        const int reference = luaL_ref(L, LUA_REGISTRYINDEX);

        BackgroundTasks::run([request = std::move(request), reference, functionName, weakScript = script->weak_from_this()] {
            Http::Response response = Http::send(request);

            const auto script = weakScript.lock();
            if (!script) return;

            script->queueCallback([response = std::move(response), reference, functionName](lua_State* L) {
                lua_rawgeti(L, LUA_REGISTRYINDEX, reference);
                luaL_unref(L, LUA_REGISTRYINDEX, reference);

                lua_pushlstring(L, response.body.data(), response.body.size());
                lua_pushinteger(L, response.status);
                lua_pushboolean(L, response.status != 0);
                if (lua_pcall(L, 3, 0, 0) == LUA_OK) return;

                const char* error = lua_tostring(L, -1);
                Logger::script(true, "{} callback error: {}", functionName, error ? error : "unknown");
                lua_pop(L, 1);
            });
        });
    }

    static Script* getScriptFromState(lua_State* L) {
        lua_getglobal(L, "_script_instance");
        if (!lua_islightuserdata(L, -1)) {
            lua_pop(L, 1);
            luaL_error(L, "Script instance not found");
            return nullptr;
        }
        auto* script = static_cast<Script*>(lua_touserdata(L, -1));
        lua_pop(L, 1);
        return script;
    }
};
