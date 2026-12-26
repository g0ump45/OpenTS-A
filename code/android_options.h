#pragma once

#ifdef __ANDROID__
#include <string>
template<class T> class DynamicVectorClass;
class Surface;
class CCINIClass;
void Android_Show_Import_Button(bool visible);
void Android_Draw_Import_Button(Surface * surface);
bool Android_Import_Button_Hit(int x, int y);
bool Android_Open_Url(char const * url);
bool Android_Open_Updates();
bool Android_Open_Game_Importer();
bool Android_Open_Host_Address();
bool Android_Open_Connection_Help();
int Android_Game_Options_Menu(void);
void Android_Match_Chat_Menu();
bool Android_Match_Chat_Button(int & x);
bool Android_Localized_Menu(void);
#include <functional>
#include <vector>

bool Android_Co_Commander_Debrief(bool won);
std::string Android_Co_Commander_Choose_Next(std::vector<std::string> const & missions,
	std::function<bool()> poll);
bool Android_Co_Commander_Wait(std::function<bool()> poll);
char const * Android_Menu_String(char const * text);
char const * Android_Mission_Text_Section(CCINIClass const & ini, char const * scenario);
int Android_Shell_Menu(char const * section, DynamicVectorClass<int> const & disabled);
int Android_Main_Menu(void);
bool Android_Has_Saved_Games(void);

std::string Android_Room_Request(std::string const & method, std::string const & id, std::string const & token,
    std::string const & name, std::string const & map, int protocol, int players, int capacity);
#endif
