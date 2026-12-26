#include "../../code/language_resources.h"
#include <cassert>
#include <vector>
#include <fstream>
#include <iostream>
#include <string_view>
int main(int argc, char ** argv) {
    assert(Compatible_Language_Format("Count %d: %s", "Cuenta %d: %s"));
    assert(!Compatible_Language_Format("Count %d", "Cuenta %s"));
    assert(!Compatible_Language_Format("Count %d", "Cuenta %n"));
    assert(Compatible_Language_Format("%*.*s", "%*.*s"));
    std::vector<unsigned char> bytes(1024);
    auto w = [&](size_t p, unsigned v) { bytes[p] = v; bytes[p+1] = v >> 8; };
    auto d = [&](size_t p, unsigned v) { w(p,v); w(p+2,v>>16); };
    w(0,0x5a4d);d(60,64);d(64,0x4550);w(70,1);w(84,224);
    w(88,0x10b);d(200,4096);d(204,512);
    d(320,512);d(324,4096);d(328,512);d(332,512);
    w(512+14,1);d(528,6);d(532,0x80000020);
    w(544+14,1);d(560,1);d(564,0x80000040);
    w(576+14,1);d(592,3082);d(596,96);
    d(608,4224);d(612,40);w(640,4);
    w(642,'H');w(644,'o');w(646,'l');w(648,'a');
    std::map<unsigned,std::string> strings;
    assert(Read_Language_Strings(bytes,10,strings));assert(strings.at(0)=="Hola");
    assert(!Read_Language_Strings(bytes,7,strings));
    w(642,0xd800);assert(!Read_Language_Strings(bytes,10,strings));

    // Both resource leaves share a block. Real Russian wins; a legacy en-US
    // table contributes only strings which actually contain Cyrillic.
    auto write_block = [&](size_t position, size_t entry, std::initializer_list<std::u16string_view> values) {
        size_t const start = position;
        d(entry, 4096 + position - 512);
        for (auto text : values) {
            w(position, text.size()); position += 2;
            for (auto ch : text) { w(position, ch); position += 2; }
        }
        for (size_t i = values.size(); i < 16; ++i) { w(position, 0); position += 2; }
        d(entry + 4, position - start);
    };
    w(576 + 14, 2);
    d(592, 0x0409); d(596, 96);
    d(600, 0x0419); d(604, 112);
    write_block(640, 608, {u"\u0410\u0411", u"Not Russian", u"\u0433\u0434 %d"});
    write_block(720, 624, {u"\u0416\u0451"});
    assert(Read_Russian_Language_Strings(bytes, strings));
    assert(strings.size() == 2);
    assert(strings.at(0) == "\xD0\x96\xD1\x91");
    assert(strings.at(2) == "\xD0\xB3\xD0\xB4 %d");
    assert(Compatible_Language_Format("Custom %d", strings.at(2)));
    assert(!Compatible_Language_Format("Custom %s", strings.at(2)));
    w(576 + 14, 1);
    assert(Read_Russian_Language_Strings(bytes, strings));
    assert(strings.at(0) == "\xD0\x90\xD0\x91" && !strings.contains(1));
    assert(Read_Language_Strings(bytes, 9, strings));
    assert(strings.at(1) == "Not Russian");
    d(592, 0x0809);
    assert(!Read_Russian_Language_Strings(bytes, strings));

    bytes.resize(40);assert(!Read_Language_Strings(bytes,10,strings));
    if(argc>1) {
        std::ifstream file(argv[1], std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(file),{});
        if (argc > 2 && std::string_view(argv[2]) == "ru") {
            assert(Read_Russian_Language_Strings(bytes, strings));
        } else {
            assert(Read_Language_Strings(bytes, argc > 2 ? std::stoi(argv[2]) : 10, strings));
        }
        std::cout << "Language resource strings: " << strings.size() << "\n";
    }
    std::cout << "Language resource tests passed\n";
}
