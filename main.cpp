// main.cpp
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <sstream>
#include <iomanip>
#include <ctime>

extern "C" {
    #include <lua.h>
    #include <lauxlib.h>
    #include <lualib.h>
}

static int writer(lua_State* L, const void* p, size_t sz, void* ud) {
    std::string* out = static_cast<std::string*>(ud);
    out->append(static_cast<const char*>(p), sz);
    return 0;
}

std::string encrypt_xor(const std::string& data, unsigned char key) {
    std::string result = data;
    for (size_t i = 0; i < data.size(); ++i) {
        result[i] ^= key;
    }
    return result;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input.lua> <output.lua>\n";
        return 1;
    }

    lua_State* L = luaL_newstate();
    luaL_openlibs(L);

    if (luaL_loadfile(L, argv[1]) != LUA_OK) {
        std::cerr << "[!] Loi load file: " << lua_tostring(L, -1) << "\n";
        lua_close(L);
        return 1;
    }

    std::string bytecode;
    lua_dump(L, writer, &bytecode, 0);
    lua_close(L);

    std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));
    std::uniform_int_distribution<int> dist(1, 255);
    unsigned char xor_key = static_cast<unsigned char>(dist(rng));

    std::string encrypted_bc = encrypt_xor(bytecode, xor_key);

    std::stringstream lua_out;
    lua_out << "-- Compiled & Obfuscated by TUANKIET C++ COMPILER\n";
    lua_out << "-- Bo TuanKiet 👹\n\n";
    lua_out << "local _K = " << (int)xor_key << "\n";
    lua_out << "local _D = {\n";

    std::vector<std::string> chunk_vars;
    int chunk_idx = 0;
    for (size_t i = 0; i < encrypted_bc.size(); i += 3) {
        std::string chunk_name = "_c" + std::to_string(chunk_idx++);
        chunk_vars.push_back(chunk_name);
        
        lua_out << "    " << chunk_name << " = {";
        for (size_t j = i; j < i + 3 && j < encrypted_bc.size(); ++j) {
            unsigned char b = encrypted_bc[j];
            int a = dist(rng) % 90 + 10;
            int c = dist(rng) % 90 + 10;
            if (j > i) lua_out << ", ";
            lua_out << "(((" << a << "+1)-" << a << ")*" << (int)b << "/1)";
        }
        lua_out << "},\n";
    }
    lua_out << "}\n";

    lua_out << R"(
local _B = ""
for _, _C in ipairs(_D) do
    for i = 1, #_C do
        _B = _B .. string.char(_C[i])
    end
end
local _S = ""
for i = 1, #_B, 2 do
    local _H = tonumber(string.sub(_B, i, i+1), 16)
    _S = _S .. string.char(bit32.bxor(_H, _K))
end
print("Bo TuanKiet 👹")
local _F, _E = loadstring(_S)
if _F then _F() else warn("Loi giai ma: " .. tostring(_E)) end
)";

    std::ofstream out(argv[2]);
    if (!out.is_open()) {
        std::cerr << "[!] Khong the tao file output.\n";
        return 1;
    }
    out << lua_out.str();
    out.close();

    std::cout << "[+] Hoan tat! File luu tai: " << argv[2] << "\n";
    return 0;
}