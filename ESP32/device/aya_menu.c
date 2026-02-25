#include "aya_menu.h"
#ifdef RTOS_USE
extern SemaphoreHandle_t lcd_mutex;
#endif

u8 menu_flag;
MenuItem *mainMenu, *ONEMenu, *TWOMenu,
    *dateMenu, *monthMenu, *weekMenu;

MenuItem *createMenuItem(const char *name, MenuCallback cb)
{
    MenuItem *item = (MenuItem *)malloc(sizeof(MenuItem));
    if (item == NULL)
        return NULL;
    strncpy(item->name, name, sizeof(item->name) - 1);
    item->name[sizeof(item->name) - 1] = '\0';
    item->callback = cb;
    item->parent = NULL;
    item->child = NULL;
    item->prev = NULL;
    item->next = NULL;
    return item;
}

void addChild(MenuItem *parent, MenuItem *child)
{
    if (!parent || !child)
        return;

    child->parent = parent;
    if (!parent->child)
    {
        parent->child = child;
    }
    else
    {
        MenuItem *last = parent->child;
        while (last->next)
            last = last->next;
        last->next = child;
        child->prev = last;
    }
}

void MENU_Init(void)
{
    mainMenu = createMenuItem("main", NULL);

    ONEMenu = createMenuItem("TIME_SETTING", NULL);
    TWOMenu = createMenuItem("SPEED", NULL);

    addChild(mainMenu, ONEMenu);
    addChild(mainMenu, TWOMenu);

    dateMenu = createMenuItem("date", Day_Setting);
    monthMenu = createMenuItem("month", Month_Setting);
    weekMenu = createMenuItem("week", Week_Setting);
    addChild(ONEMenu, dateMenu);
    addChild(ONEMenu, monthMenu);
    addChild(ONEMenu, weekMenu);
}

void displayMenu(MenuItem *menu)
{
    if (!menu)
        return;
    xSemaphoreTake(lcd_mutex, portMAX_DELAY);
    MENU_SHOW_LCD(110, MENU_FONT_SIZE * 0, menu->name);
    xSemaphoreGive(lcd_mutex);
    if (menu->child)
    {
        MenuItem *child = menu->child;
        int index = 1;
        while (child)
        {
            xSemaphoreTake(lcd_mutex, portMAX_DELAY);
            MENU_SHOW_LCD(0, index * 20, child->name);
            xSemaphoreGive(lcd_mutex);
            child = child->next;
            index++;
        }
    }
}

int getChildCount(MenuItem *menu)
{
    if (!menu || !menu->child)
        return 0;
    int count = 0;
    MenuItem *child = menu->child;
    while (child)
    {
        count++;
        child = child->next;
    }
    return count;
}

MenuItem *getChildAtIndex(MenuItem *menu, int index)
{
    if (!menu || !menu->child)
        return NULL;
    MenuItem *child = menu->child;
    int count = 0;
    while (child && count < index)
    {
        child = child->next;
        count++;
    }
    return child;
}

void navigateMenu(void)
{
    static MenuItem *current_menu = NULL;
    static int current_index = 0;

    if (!current_menu)
    {
        current_menu = mainMenu;
        current_index = 0;
    }

    displayMenu(current_menu);
    // 加锁保护整个菜单显示过程（如果底层 LCD 函数未加锁）
    xSemaphoreTake(lcd_mutex, portMAX_DELAY);
    MENU_SHOW_LCD(MENU_MAX_ITEMS, (current_index + 1) * 20, "<-");
    xSemaphoreGive(lcd_mutex); // 先释放锁，避免长时间占用
    if (keyhandle[0].key_state == key_press)
    {
        xSemaphoreTake(lcd_mutex, portMAX_DELAY);
        MENU_CLEAR;
        xSemaphoreGive(lcd_mutex);

        current_index++;
        if (current_index >= getChildCount(current_menu))
            current_index = 0;
        printf("下移光标\n");
        keyhandle[0].key_state = key_release;
    }
    if (keyhandle[1].key_state == key_press)
    {
        xSemaphoreTake(lcd_mutex, portMAX_DELAY);
        MENU_CLEAR;
        xSemaphoreGive(lcd_mutex);

        if (current_index > 0)
            current_index--;
        else
            current_index = getChildCount(current_menu) - 1;
        printf("上移光标\n");
        keyhandle[1].key_state = key_release;
    }

    if (keyhandle[2].key_state == key_press)
    {
        xSemaphoreTake(lcd_mutex, portMAX_DELAY);
        MENU_CLEAR;
        xSemaphoreGive(lcd_mutex);

        MenuItem *selected = getChildAtIndex(current_menu, current_index);
        if (selected)
        {
            if (selected->child)
            {
                current_menu = selected;
                current_index = 0;
            }
            if (selected->callback != NULL)
            {
                selected->callback();
            }
        }
        keyhandle[2].key_state = key_release;
    }

    if (keyhandle[2].key_state == key_doubleclick)
    {
        xSemaphoreTake(lcd_mutex, portMAX_DELAY);
        MENU_CLEAR;
        xSemaphoreGive(lcd_mutex);
        if (current_menu->parent)
        {
            current_menu = current_menu->parent;
            current_index = 0;
        }
        keyhandle[2].key_state = key_release;
    }
}
