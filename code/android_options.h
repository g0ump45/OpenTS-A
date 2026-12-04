#pragma once

#ifdef __ANDROID__
#include <string>
template<class T> class DynamicVectorClass;
class Surface;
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
int Android_Shell_Menu(char const * section, DynamicVectorClass<int> const & disabled);
int Android_Main_Menu(void);
bool Android_Has_Saved_Games(void);

std::string Android_Room_Request(std::string const & method, std::string const & id, std::string const & token,
    std::string const & name, std::string const & map, int protocol, int players, int capacity);
#endif
