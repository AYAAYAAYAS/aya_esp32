#ifndef _MENU_H
#define _MENU_H

#include "main.h"

#define MENU_CLEAR                      LCD_Clear(RED);
#define MENU_SHOW_LCD(y,x,str)          LCD_ShowString(y,x,str,WHITE,RED,2);
#define MENU_FONT_SIZE                  10
#define MENU_MAX_ITEMS                  160
#define MENU_KEY                        key 
typedef void (*MenuCallback)(void);
typedef struct MenuItem {
    char name[50];
    MenuCallback callback;
    struct MenuItem* parent;  
    struct MenuItem* child;   
    struct MenuItem* prev;    
    struct MenuItem* next;    
} MenuItem;
extern int GPS_Flag_,TASK_1_FLAG,cb_flag;
void navigateMenu(void);

MenuItem *createMenuItem(const char *name,MenuCallback cb);
void addChild(MenuItem *parent, MenuItem *child);
void displayMenu(MenuItem *menu);
void MENU_Init(void);

extern u8 menu_flag;
extern MenuItem *mainMenu;
#endif // _MENU_H

