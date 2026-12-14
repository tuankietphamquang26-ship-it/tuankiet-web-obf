// main.cpp - TUANKIET C++ 3-LAYER MATH JUNK COMPILER (Delta X)
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <sstream>
#include <ctime>

// Hàm XOR
std::string encrypt_xor(const std::string& data, unsigned char key) {
    std::string result = data;
    for (size_t i = 0; i < data.size(); ++i) result[i] ^= key;
    return result;
}

// Hàm Base64 Encode
std::string base64_encode(const std::string& in) {
    static const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    int val = 0, valb = -6;
    for (unsigned char c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(chars[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(chars[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input.lua> <output.lua>\n";
        return 1;
    }

    std::ifstream in(argv[1], std::ios::binary);
    if (!in.is_open()) {
        std::cerr << "[!] Khong the mo file input.\n";
        return 1;
    }
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));
    std::uniform_int_distribution<int> dist(1, 255);
    
    unsigned char key1 = static_cast<unsigned char>(dist(rng));
    unsigned char key2 = static_cast<unsigned char>(dist(rng));
    unsigned char key3 = static_cast<unsigned char>(dist(rng));

    // --- LỚP 1: XOR(K1) + Base64 ---
    std::string xored1 = encrypt_xor(content, key1);
    std::string b64_str1 = base64_encode(xored1);

    // --- LỚP 2: XOR(K2) + MATH JUNK ---
    std::string xored2 = encrypt_xor(b64_str1, key2);
    std::stringstream layer2_code;
    layer2_code << "local _D={";
    int chunk_idx = 0;
    
    for (size_t i = 0; i < xored2.size(); i += 3) {
        layer2_code << "_c" << chunk_idx++ << "={";
        for (size_t j = i; j < i + 3 && j < xored2.size(); ++j) {
            unsigned char b = static_cast<unsigned char>(xored2[j]);
            int a = dist(rng) % 90 + 10;
            if (j > i) layer2_code << ",";
            // TOÁN RÁC ĐÂY: (((a+1)-a)*b/1)
            layer2_code << "(((" << a << "+1)-" << a << ")*" << (int)b << "/1)";
        }
        layer2_code << "}";
        if (i + 3 < xored2.size()) layer2_code << ",";
    }
    layer2_code << "};_G._D=_D;_G._K2=" << (int)key2 << ";_G._K1=" << (int)key1 << ";";
    std::string layer2_str = layer2_code.str();

    // --- LỚP 3: XOR(K3) + Base64 ---
    std::string xored3 = encrypt_xor(layer2_str, key3);
    std::string b64_str3 = base64_encode(xored3);

    // --- SINH FILE LUA HOÀN CHỈNH (1 DÒNG) ---
    std::stringstream out_code;
    out_code << "-- Bo TuanKiet | 3-LAYER MATH JUNK\n";
    out_code << "local _K3=" << (int)key3 << ";local _B3=\"" << b64_str3 << "\";";
    out_code << "local _T3={};for i=1,#_B3 do local c=_B3:sub(i,i);local v=c:byte();"
             << "if v>=65 and v<=90 then v=v-65 elseif v>=97 and v<=122 then v=v-71 "
             << "elseif v>=48 and v<=57 then v=v+4 elseif c==\"+\" then v=62 "
             << "elseif c==\"/\" then v=63 else v=-1 end;"
             << "if v>=0 then table.insert(_T3,v) end end;"
             << "local _O3={};local _P=0;local _Q=0;for i=1,#_T3 do _Q=_Q*64+_T3[i];_P=_P+6;"
             << "if _P>=8 then _P=_P-8;local c=math.floor(_Q/2^_P)%256;"
             << "table.insert(_O3,string.char(bit32.bxor(c,_K3)));_Q=_Q%2^_P end end;"
             << "local _L2=table.concat(_O3);";
    
    // Ẩn loadstring
    out_code << "local _ENV=getfenv();local _LS=_ENV[\"load\"..\"string\"];";
    out_code << "local _F2,_E2=_LS(_L2);if not _F2 then warn(\"L2_ERR:\"..tostring(_E2)) return end;_F2();";
    
    // Giải mã Lớp 2 sau khi _F2 chạy (dùng _G._D, _G._K1, _G._K2)
    out_code << "local _D=_G._D;local _K1=_G._K1;local _K2=_G._K2;";
    out_code << "local _B=\"\";for _,C in ipairs(_D) do for i=1,#C do _B=_B..string.char(C[i]) end end;";
    out_code << "local _B1={};for i=1,#_B do _B1[i]=string.char(bit32.bxor(_B:byte(i),_K2)) end;";
    out_code << "local _B64=table.concat(_B1);";
    out_code << "local _T={};for i=1,#_B64 do local c=_B64:sub(i,i);local v=c:byte();"
             << "if v>=65 and v<=90 then v=v-65 elseif v>=97 and v<=122 then v=v-71 "
             << "elseif v>=48 and v<=57 then v=v+4 elseif c==\"+\" then v=62 "
             << "elseif c==\"/\" then v=63 else v=-1 end;"
             << "if v>=0 then table.insert(_T,v) end end;";
    out_code << "local _O={};local _P2=0;local _Q2=0;for i=1,#_T do _Q2=_Q2*64+_T[i];_P2=_P2+6;"
             << "if _P2>=8 then _P2=_P2-8;local c=math.floor(_Q2/2^_P2)%256;"
             << "table.insert(_O,string.char(bit32.bxor(c,_K1)));_Q2=_Q2%2^_P2 end end;";
    out_code << "local _S=table.concat(_O);local _F,_E=_LS(_S);"
             << "if _F then print(\"Bo TuanKiet\");_F() else warn(\"L1_ERR:\"..tostring(_E)) end";

    std::ofstream out(argv[2]);
    if (!out.is_open()) {
        std::cerr << "[!] Khong the tao file output.\n";
        return 1;
    }
    out << out_code.str();
    out.close();

    std::cout << "[+] Hoan tat! File 3-Layer Math Junk luu tai: " << argv[2] << "\n";
    return 0;
}
