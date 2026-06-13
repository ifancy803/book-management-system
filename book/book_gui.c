#include <windows.h>
#include <stdarg.h>
#include "book.h"

/* ==================== 颜色 ==================== */
#define CLR_BG           RGB(20,  30,  50)
#define CLR_PANEL_BG     RGB(25,  35,  55)
#define CLR_TEXT         RGB(255, 255, 255)
#define CLR_BTN          RGB(200, 160, 50)
#define CLR_BTN_TEXT     RGB(20,  30,  50)
#define CLR_ACCENT       RGB(0,   200, 200)
#define CLR_INPUT_BG     RGB(40,  55,  80)
#define CLR_INPUT_BORDER RGB(100, 140, 180)
#define CLR_TABLE_HEAD   RGB(0,   150, 150)
#define CLR_ROW_EVEN     RGB(30,  40,  60)
#define CLR_ROW_ODD      RGB(38,  48,  68)
#define CLR_DIALOG_BG    RGB(30,  42,  65)
#define CLR_DIALOG_BORDER RGB(0, 200, 200)
#define CLR_RED           RGB(255, 80, 80)
#define CLR_GREEN         RGB(80,  255, 100)

#define WIN_W  900
#define WIN_H  700

/* ==================== 页面状态 — 简化版 ==================== */
typedef enum { PAGE_LOGIN, PAGE_ADMIN_PANEL, PAGE_READER_PANEL } PageState;
typedef enum { TAB_LOGIN, TAB_REGISTER, TAB_FORGOT } LoginTab;

typedef struct { int x, y, w, h; const char *text; int enabled; } Button;

typedef struct {
    int x, y, w, h;
    char label[32];
    char buffer[64];
    int is_password;
    int active;
} InlineInput;

/* ==================== 全局状态 ==================== */
static PageState  g_page      = PAGE_LOGIN;
static LoginTab   g_login_tab = TAB_LOGIN;
static int        g_running   = 1;
static Reader    *g_current_reader = NULL;

/* 登录页内嵌输入框 */
static InlineInput g_login_id;
static InlineInput g_login_pw;
static InlineInput g_reg_id, g_reg_pw, g_reg_name, g_reg_mishi;
static InlineInput g_fg_id, g_fg_mishi, g_fg_newpw;
static InlineInput *g_login_active_input = NULL;

/* 对话框（管理员/读者面板功能用） */
#define MAX_DLG_FIELDS 8
typedef struct {
    int x, y, w, h;
    char label[32]; char buffer[64]; int is_password;
} InputField;
static int         g_dlg_active = 0;
static char        g_dlg_title[64];
static InputField  g_dlg_fields[MAX_DLG_FIELDS];
static int         g_dlg_count = 0, g_dlg_focus = 0;
static int         g_dlg_case = -1, g_dlg_role = 0;

/* 分页 */
static int   g_page_offset = 0, g_total_pages = 1;
static Book *g_admin_display = NULL, *g_reader_display = NULL;

/* 消息 */
static char g_msg[256]; static int g_msg_timer;

/* 字体 */
static HFONT g_font14, g_font16, g_font18, g_font20, g_font32;

/* ==================== GDI 工具 ==================== */

static void rr(HDC hdc, int x1, int y1, int x2, int y2, int r, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c); HPEN pn = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ ob = SelectObject(hdc, br), op = SelectObject(hdc, pn);
    RoundRect(hdc, x1, y1, x2, y2, r, r);
    SelectObject(hdc, ob); SelectObject(hdc, op);
    DeleteObject(br); DeleteObject(pn);
}

static HFONT mkfont(int sz) {
    return CreateFont(sz, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                      DEFAULT_PITCH, TEXT("Microsoft YaHei"));
}

static void tc(HDC hdc, int x, int y, int w, int h, const char *t, COLORREF c, HFONT f) {
    SetTextColor(hdc, c); SetBkMode(hdc, TRANSPARENT);
    HGDIOBJ of = SelectObject(hdc, f);
    RECT rc = {x, y, x+w, y+h};
    DrawTextA(hdc, t, -1, &rc, DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(hdc, of);
}

static void tl(HDC hdc, int x, int y, int w, int h, const char *t, COLORREF c, HFONT f) {
    SetTextColor(hdc, c); SetBkMode(hdc, TRANSPARENT);
    HGDIOBJ of = SelectObject(hdc, f);
    RECT rc = {x+4, y, x+w, y+h};
    DrawTextA(hdc, t, -1, &rc, DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    SelectObject(hdc, of);
}

static void dbtn(HDC hdc, Button *b) {
    rr(hdc, b->x, b->y, b->x+b->w, b->y+b->h, 8, b->enabled ? CLR_BTN : CLR_INPUT_BG);
    tc(hdc, b->x, b->y, b->w, b->h, b->text, CLR_BTN_TEXT, g_font18);
}

static int bhit(Button *b, int mx, int my) {
    return b->enabled && mx>=b->x && mx<=b->x+b->w && my>=b->y && my<=b->y+b->h;
}

/* ==================== 内嵌输入框 ==================== */

static void init_input(InlineInput *inp, int x, int y, int w, int h,
                        const char *label, int is_pw) {
    inp->x = x; inp->y = y; inp->w = w; inp->h = h;
    strcpy(inp->label, label);
    inp->is_password = is_pw;
    inp->active = 0;
    memset(inp->buffer, 0, sizeof(inp->buffer));
}

static void draw_inline_input(HDC hdc, InlineInput *f) {
    int is_active = (f == g_login_active_input);
    tl(hdc, f->x, f->y-20, f->w, 18, f->label, CLR_ACCENT, g_font16);
    rr(hdc, f->x, f->y, f->x+f->w, f->y+f->h, 6,
       is_active ? CLR_INPUT_BORDER : CLR_INPUT_BG);

    char d[64] = {0};
    if (f->is_password) {
        int l = (int)strlen(f->buffer);
        for (int i = 0; i < l && i < 31; i++) d[i] = '*';
    } else strcpy(d, f->buffer);

    tl(hdc, f->x+4, f->y+2, f->w-6, f->h-4, d, CLR_TEXT, g_font16);

    if (is_active && ((int)time(NULL)%2==0)) {
        SIZE sz; GetTextExtentPoint32A(hdc, d, (int)strlen(d), &sz);
        HPEN pn = CreatePen(PS_SOLID, 1, CLR_TEXT);
        HGDIOBJ op = SelectObject(hdc, pn);
        MoveToEx(hdc, f->x+6+sz.cx, f->y+5, NULL);
        LineTo(hdc, f->x+6+sz.cx, f->y+f->h-5);
        SelectObject(hdc, op); DeleteObject(pn);
    }
}

static int inp_hit(InlineInput *f, int mx, int my) {
    return mx>=f->x && mx<=f->x+f->w && my>=f->y && my<=f->y+f->h;
}

static void inp_key(InlineInput *f, char ch) {
    int len = (int)strlen(f->buffer);
    if (ch == '\b') { if (len>0) f->buffer[--len] = '\0'; }
    else if (ch >= 32 && ch < 127 && len < 60) { f->buffer[len++] = ch; f->buffer[len] = '\0'; }
}

/* ==================== 对话框 ==================== */

static void init_dialog(const char *title, int n) {
    g_dlg_active = 1; g_dlg_focus = 0; g_dlg_count = n;
    strcpy(g_dlg_title, title);
    for (int i = 0; i < n; i++) memset(g_dlg_fields[i].buffer, 0, sizeof(g_dlg_fields[i].buffer));
}

static void draw_dialog(HDC hdc) {
    int dw = 520, dh = 60 + g_dlg_count*55 + 50;
    int dx = (WIN_W-dw)/2, dy = (WIN_H-dh)/2;

    HBRUSH ov = CreateSolidBrush(RGB(0,0,0));
    RECT orc = {0, 0, WIN_W, WIN_H};
    FillRect(hdc, &orc, ov); DeleteObject(ov);

    rr(hdc, dx, dy, dx+dw, dy+dh, 12, CLR_DIALOG_BG);
    tc(hdc, dx+10, dy+10, dw-20, 35, g_dlg_title, CLR_ACCENT, g_font20);

    HPEN pn = CreatePen(PS_SOLID,1,CLR_DIALOG_BORDER);
    HGDIOBJ op = SelectObject(hdc, pn);
    MoveToEx(hdc, dx+15, dy+48, NULL); LineTo(hdc, dx+dw-15, dy+48);
    SelectObject(hdc, op); DeleteObject(pn);

    for (int i = 0; i < g_dlg_count; i++) {
        InputField *f = &g_dlg_fields[i];
        f->x = dx+30; f->y = dy+55+i*55; f->w = dw-60; f->h = 30;

        tl(hdc, f->x, f->y-20, f->w, 18, f->label, CLR_ACCENT, g_font16);
        rr(hdc, f->x, f->y, f->x+f->w, f->y+f->h, 5,
           (i==g_dlg_focus) ? CLR_INPUT_BORDER : CLR_INPUT_BG);

        char d[64] = {0};
        if (f->is_password) { int l=(int)strlen(f->buffer); for(int i=0;i<l&&i<31;i++)d[i]='*'; }
        else strcpy(d, f->buffer);

        tl(hdc, f->x+4, f->y+2, f->w-6, f->h-4, d, CLR_TEXT, g_font16);

        if (i==g_dlg_focus && ((int)time(NULL)%2==0)) {
            SIZE sz; GetTextExtentPoint32A(hdc, d, (int)strlen(d), &sz);
            HPEN pn2 = CreatePen(PS_SOLID,1,CLR_TEXT);
            HGDIOBJ op2 = SelectObject(hdc, pn2);
            MoveToEx(hdc, f->x+6+sz.cx, f->y+5, NULL);
            LineTo(hdc, f->x+6+sz.cx, f->y+f->h-5);
            SelectObject(hdc, op2); DeleteObject(pn2);
        }
    }

    int by = dy+dh-42;
    Button ok = {dx+dw/2-115, by, 100, 32, "确认", 1};
    Button cc = {dx+dw/2+15, by, 100, 32, "取消", 1};
    dbtn(hdc, &ok); dbtn(hdc, &cc);
}

static int dlg_hit(int mx, int my) {
    int dw=520, dh=60+g_dlg_count*55+50, dx=(WIN_W-dw)/2, dy=(WIN_H-dh)/2;
    int by=dy+dh-42;
    if (mx>=dx+dw/2-115 && mx<=dx+dw/2-115+100 && my>=by && my<=by+32) return 1;
    if (mx>=dx+dw/2+15  && mx<=dx+dw/2+15+100 && my>=by && my<=by+32) return -1;
    for (int i=0; i<g_dlg_count; i++)
        if (mx>=g_dlg_fields[i].x && mx<=g_dlg_fields[i].x+g_dlg_fields[i].w &&
            my>=g_dlg_fields[i].y && my<=g_dlg_fields[i].y+g_dlg_fields[i].h) return i+100;
    return 0;
}

static void dlg_key(char ch) {
    InputField *f = &g_dlg_fields[g_dlg_focus];
    int len = (int)strlen(f->buffer);
    if (ch=='\b') { if(len>0)f->buffer[--len]='\0'; }
    else if (ch>=32 && ch<127 && len<60) { f->buffer[len++]=ch; f->buffer[len]='\0'; }
}

/* ==================== 消息 ==================== */
static void set_msg(const char *fmt, ...) {
    va_list a; va_start(a,fmt); vsprintf(g_msg,fmt,a); va_end(a);
    g_msg_timer = 120;
}

/* ==================== 页头 / 状态栏 ==================== */
static void draw_header(HDC hdc, const char *title) {
    RECT rc={0,0,WIN_W,42}; HBRUSH br=CreateSolidBrush(CLR_PANEL_BG);
    FillRect(hdc,&rc,br); DeleteObject(br);
    HPEN pn=CreatePen(PS_SOLID,1,CLR_ACCENT); HGDIOBJ op=SelectObject(hdc,pn);
    MoveToEx(hdc,0,43,NULL); LineTo(hdc,WIN_W,43);
    SelectObject(hdc,op); DeleteObject(pn);
    char b[128]; sprintf(b,"  图书管理系统 - %s",title);
    tl(hdc,10,8,WIN_W-20,28,b,CLR_ACCENT,g_font20);
}

static void draw_status(HDC hdc) {
    RECT rc={0,WIN_H-30,WIN_W,WIN_H}; HBRUSH br=CreateSolidBrush(CLR_PANEL_BG);
    FillRect(hdc,&rc,br); DeleteObject(br);
    HPEN pn=CreatePen(PS_SOLID,1,CLR_ACCENT); HGDIOBJ op=SelectObject(hdc,pn);
    MoveToEx(hdc,0,WIN_H-31,NULL); LineTo(hdc,WIN_W,WIN_H-31);
    SelectObject(hdc,op); DeleteObject(pn);
    if (g_msg_timer>0) { tl(hdc,15,WIN_H-24,600,20,g_msg,CLR_ACCENT,g_font14); g_msg_timer--; }
}

/* ==================== 表格 ==================== */
static void draw_table(HDC hdc, Book *list, int page) {
    int tx=220, ty=60, cw[7]={80,60,100,80,60,60,60}, rh=28;
    const char *hd[]={"类别","编号","书名","作者","价格","已借","未借"};
    int t=0; Book *p=list; while(p){t++;p=p->next;}
    g_total_pages=(t+PAGE_SIZE-1)/PAGE_SIZE; if(g_total_pages<1)g_total_pages=1;
    if(page>=g_total_pages)page=g_total_pages-1; if(page<0)page=0;

    char b[128]; sprintf(b,"第%d/%d页",page+1,g_total_pages);
    tl(hdc,tx,20,200,30,b,CLR_ACCENT,g_font20);

    int xp=tx;
    for(int i=0;i<7;i++){
        rr(hdc,xp,ty,xp+cw[i],ty+rh,3,CLR_TABLE_HEAD);
        tc(hdc,xp,ty,cw[i],rh,hd[i],CLR_TEXT,g_font14); xp+=cw[i];
    }
    p=list; for(int s=0;s<page*PAGE_SIZE&&p;s++)p=p->next;
    for(int r=0;r<PAGE_SIZE;r++){
        if(!p)break;
        int ry=ty+rh+r*rh; COLORREF bg=(r%2==0)?CLR_ROW_EVEN:CLR_ROW_ODD;
        xp=tx;
        for(int i=0;i<7;i++){
            rr(hdc,xp,ry,xp+cw[i],ry+rh,2,bg);
            char c[64];
            switch(i){
                case 0:sprintf(c,"%s",p->type);break;
                case 1:sprintf(c,"%d",p->num);break;
                case 2:sprintf(c,"%s",p->Name);break;
                case 3:sprintf(c,"%s",p->author);break;
                case 4:sprintf(c,"%.1f",p->price);break;
                case 5:sprintf(c,"%d",p->lendnum);break;
                case 6:sprintf(c,"%d",p->nolend);break;
            }
            tc(hdc,xp,ry,cw[i],rh,c,CLR_TEXT,g_font14); xp+=cw[i];
        }
        p=p->next;
    }
    if(g_total_pages>1){
        int by=ty+rh+PAGE_SIZE*rh+10;
        Button bp={tx,by,80,28,"上一页",page>0};
        Button bn={tx+90,by,80,28,"下一页",page<g_total_pages-1};
        dbtn(hdc,&bp); dbtn(hdc,&bn);
    }
}

/* ==================== 登录页绘制 ==================== */
static void draw_login_page(HDC hdc) {
    HBRUSH br = CreateSolidBrush(CLR_BG);
    RECT rc = {0, 0, WIN_W, WIN_H}; FillRect(hdc, &rc, br); DeleteObject(br);

    /* 顶部标题 */
    tc(hdc, 0, 40, WIN_W, 50, "图 书 管 理 系 统", CLR_ACCENT, g_font32);

    /* Tab 切换 */
    int cx = WIN_W/2 - 210;
    Button tabs[] = {
        {cx, 110, 130, 36, "登录", 1},
        {cx+140, 110, 130, 36, "注册", 1},
        {cx+280, 110, 130, 36, "忘记密码", 1},
    };
    for (int i = 0; i < 3; i++) {
        tabs[i].enabled = (g_login_tab != i);
        dbtn(hdc, &tabs[i]);
    }

    /* 输入区 Y 起点 */
    int iy = 170, ix = WIN_W/2 - 160;

    if (g_login_tab == TAB_LOGIN) {
        /* === 登录表单 === */
        g_login_id.x = ix; g_login_id.y = iy; g_login_id.w = 320; g_login_id.h = 34;
        g_login_pw.x = ix; g_login_pw.y = iy+65; g_login_pw.w = 320; g_login_pw.h = 34;
        draw_inline_input(hdc, &g_login_id);
        draw_inline_input(hdc, &g_login_pw);

        Button blog = {ix, iy+140, 320, 42, "登 录", 1};
        dbtn(hdc, &blog);

        tl(hdc, ix, iy+200, 320, 20, "管理员 / 读者共用一处登录 & 系统自动区分角色", (COLORREF)RGB(120,160,180), g_font14);
    } else if (g_login_tab == TAB_REGISTER) {
        /* === 注册表单 === */
        g_reg_id.x=ix; g_reg_id.y=iy; g_reg_id.w=320; g_reg_id.h=34;
        g_reg_pw.x=ix; g_reg_pw.y=iy+55; g_reg_pw.w=320; g_reg_pw.h=34;
        g_reg_name.x=ix; g_reg_name.y=iy+110; g_reg_name.w=320; g_reg_name.h=34;
        g_reg_mishi.x=ix; g_reg_mishi.y=iy+165; g_reg_mishi.w=320; g_reg_mishi.h=34;
        draw_inline_input(hdc, &g_reg_id);
        draw_inline_input(hdc, &g_reg_pw);
        draw_inline_input(hdc, &g_reg_name);
        draw_inline_input(hdc, &g_reg_mishi);

        Button breg = {ix, iy+225, 320, 42, "注 册", 1};
        dbtn(hdc, &breg);
    } else {
        /* === 忘记密码 === */
        g_fg_id.x=ix; g_fg_id.y=iy; g_fg_id.w=320; g_fg_id.h=34;
        g_fg_mishi.x=ix; g_fg_mishi.y=iy+65; g_fg_mishi.w=320; g_fg_mishi.h=34;
        g_fg_newpw.x=ix; g_fg_newpw.y=iy+130; g_fg_newpw.w=320; g_fg_newpw.h=34;
        draw_inline_input(hdc, &g_fg_id);
        draw_inline_input(hdc, &g_fg_mishi);
        draw_inline_input(hdc, &g_fg_newpw);

        Button bfg = {ix, iy+190, 320, 42, "重置密码", 1};
        dbtn(hdc, &bfg);
    }

    /* 退出按钮（所有Tab共享） */
    Button bexit = {WIN_W/2 - 50, WIN_H - 60, 100, 32, "退出系统", 1};
    dbtn(hdc, &bexit);

    draw_status(hdc);
}

/* ==================== 面板页 ==================== */
static void draw_panel(HDC hdc, const char *title, Button *btns, int cnt,
                        Book *display, const char *info) {
    HBRUSH br = CreateSolidBrush(CLR_BG);
    RECT rc = {0, 0, WIN_W, WIN_H}; FillRect(hdc, &rc, br); DeleteObject(br);
    draw_header(hdc, title);

    /* 左侧按钮区 */
    RECT sr = {0, 44, 210, WIN_H-30};
    br = CreateSolidBrush(CLR_PANEL_BG); FillRect(hdc, &sr, br); DeleteObject(br);
    HPEN pn = CreatePen(PS_SOLID, 1, CLR_ACCENT);
    HGDIOBJ op = SelectObject(hdc, pn);
    MoveToEx(hdc, 211, 44, NULL); LineTo(hdc, 211, WIN_H-30);
    SelectObject(hdc, op); DeleteObject(pn);

    for (int i = 0; i < cnt; i++) {
        btns[i].x = 10; btns[i].y = 60 + i*55;
        btns[i].w = 190; btns[i].h = 40;
        dbtn(hdc, &btns[i]);
    }

    /* 右侧信息 */
    if (info) tl(hdc, 220, 48, 600, 20, info, CLR_ACCENT, g_font14);

    /* 表格 */
    if (display) draw_table(hdc, display, g_page_offset);
    else tc(hdc, 320, 280, 500, 40, "请选择左侧功能按钮", CLR_ACCENT, g_font20);

    /* 状态栏在按钮之前绘制，避免覆盖 */
    draw_status(hdc);

    /* 返回按钮在状态栏上方 */
    Button bk = {5, WIN_H-33, 100, 28, "返回登录", 1};
    dbtn(hdc, &bk);
}

static void draw_admin_panel(HDC hdc) {
    Button btns[] = {
        {0,0,0,0,"新增图书",1}, {0,0,0,0,"更改图书",1},
        {0,0,0,0,"删除图书",1}, {0,0,0,0,"查找图书",1},
        {0,0,0,0,"显示所有",1}, {0,0,0,0,"清空所有",1},
    };
    draw_panel(hdc, "管理员", btns, 6, g_admin_display, NULL);
}

static void draw_reader_panel(HDC hdc) {
    char hdr[64]; sprintf(hdr, "读者 - %s", g_current_reader?g_current_reader->name:"");
    Button btns[] = {
        {0,0,0,0,"借阅图书",1}, {0,0,0,0,"归还图书",1},
        {0,0,0,0,"查找图书",1}, {0,0,0,0,"显示所有",1},
        {0,0,0,0,"个人信息",1}, {0,0,0,0,"修改密码",1},
    };
    char info[128] = "";
    if (g_current_reader)
        sprintf(info, "账号:%d  已借:%d/%d  密保:%s",
                g_current_reader->id, g_current_reader->ld,
                g_current_reader->maxnum, g_current_reader->mishi);
    draw_panel(hdc, hdr, btns, 6, g_reader_display, info);
}

/* ==================== 登录页 — 按钮点击处理 ==================== */

static void do_login(void) {
    /* 先查管理员 */
    int id = atoi(g_login_id.buffer);
    Admin *a = admin_login(g_admins, id, atoi(g_login_pw.buffer));
    if (a) {
        set_msg("管理员登录成功！");
        g_page = PAGE_ADMIN_PANEL; g_page_offset = 0;
        return;
    }

    /* 再查读者 */
    Reader *r = reader_login(g_readers, id, g_login_pw.buffer);
    if (r == (Reader*)-1) {
        set_msg("账号已被锁定，请等待或使用密保找回！");
    } else if (r) {
        g_current_reader = r;
        set_msg("登录成功！欢迎 %s！", r->name);
        g_page = PAGE_READER_PANEL; g_page_offset = 0;
    } else {
        set_msg("账号或密码错误！");
    }

    /* 清空密码框 */
    memset(g_login_pw.buffer, 0, sizeof(g_login_pw.buffer));
}

static void do_register(void) {
    int id = atoi(g_reg_id.buffer);
    int ret = register_reader(&g_readers, id, g_reg_pw.buffer,
                              g_reg_name.buffer, g_reg_mishi.buffer);
    if (ret == 1) {
        set_msg("注册成功！请切换到登录Tab登录。");
        g_login_tab = TAB_LOGIN;
        /* 回填账号 */
        strcpy(g_login_id.buffer, g_reg_id.buffer);
        memset(g_login_pw.buffer, 0, sizeof(g_login_pw.buffer));
        g_login_active_input = &g_login_pw;
    } else if (ret == -1) {
        set_msg("该账号已存在！");
    } else {
        set_msg("注册失败！");
    }
    memset(g_reg_pw.buffer, 0, sizeof(g_reg_pw.buffer));
}

static void do_forgot(void) {
    int id = atoi(g_fg_id.buffer);
    Reader *p = g_readers;
    while (p) { if (p->id == id) break; p = p->next; }
    if (p && strcmp(p->mishi, g_fg_mishi.buffer) == 0) {
        strcpy(p->secret, g_fg_newpw.buffer);
        p->login_fails = 0; p->lock_until = 0;
        set_msg("密保验证成功，密码已重置！请登录。");
        g_login_tab = TAB_LOGIN;
        strcpy(g_login_id.buffer, g_fg_id.buffer);
        g_login_active_input = &g_login_pw;
    } else {
        set_msg("账号不存在或密保答案错误！");
    }
    memset(g_fg_mishi.buffer, 0, sizeof(g_fg_mishi.buffer));
    memset(g_fg_newpw.buffer, 0, sizeof(g_fg_newpw.buffer));
}

/* ==================== 对话框业务 ==================== */

static void ad_dlg_result(int c) {
    switch (c) {
    case 0: /* 新增 */
        add_book(&g_books, g_dlg_fields[0].buffer, atoi(g_dlg_fields[1].buffer),
                 g_dlg_fields[2].buffer, g_dlg_fields[3].buffer,
                 (float)atof(g_dlg_fields[4].buffer), atoi(g_dlg_fields[5].buffer));
        set_msg("图书《%s》添加成功！", g_dlg_fields[2].buffer); break;
    case 1: { /* 更改 */
        Book *b = find_book_by_name_exact(g_books, g_dlg_fields[0].buffer);
        if (!b) { set_msg("未找到《%s》！", g_dlg_fields[0].buffer); break; }
        if (strlen(g_dlg_fields[1].buffer)>0) strcpy(b->type, g_dlg_fields[1].buffer);
        if (strlen(g_dlg_fields[2].buffer)>0) b->num = atoi(g_dlg_fields[2].buffer);
        if (strlen(g_dlg_fields[3].buffer)>0) strcpy(b->Name, g_dlg_fields[3].buffer);
        if (strlen(g_dlg_fields[4].buffer)>0) strcpy(b->author, g_dlg_fields[4].buffer);
        if (strlen(g_dlg_fields[5].buffer)>0) b->price = (float)atof(g_dlg_fields[5].buffer);
        if (strlen(g_dlg_fields[6].buffer)>0) b->nolend = atoi(g_dlg_fields[6].buffer);
        set_msg("图书信息修改成功！"); break;
    }
    case 2: { /* 删除 */
        char *kw = g_dlg_fields[0].buffer; int dn = atoi(g_dlg_fields[1].buffer);
        Book *m = find_book_by_name(g_books, kw);
        int cnt = get_book_count(m);
        if (cnt==0) { set_msg("未找到匹配的图书！"); free_book_list(&m); break; }
        if (cnt==1) {
            if (m->lendnum>0) set_msg("《%s》有借出记录，无法删除！", m->Name);
            else { delete_book(&g_books, m->Name, m->num); set_msg("图书《%s》已删除！", m->Name); }
        } else {
            if (dn<=0) { set_msg("找到%d条匹配，请输入编号精确删除！", cnt); free_book_list(&m); break; }
            Book *mb = find_book_by_num(g_books, dn);
            if (mb && str_contains(mb->Name, kw)) {
                if (mb->lendnum>0) set_msg("《%s》有借出记录，无法删除！", mb->Name);
                else { delete_book(&g_books, mb->Name, mb->num); set_msg("图书《%s》已删除！", mb->Name); }
            } else set_msg("未找到匹配编号的图书！");
        }
        free_book_list(&m); break;
    }
    case 3: /* 查找 */
        free_book_list(&g_admin_display);
        g_admin_display = find_book_by_name(g_books, g_dlg_fields[0].buffer);
        g_page_offset = 0;
        if (get_book_count(g_admin_display)==0) set_msg("未找到匹配的图书！"); break;
    case 5: /* 清空 */
        if (strcmp(g_dlg_fields[0].buffer, "YES")==0) {
            free_book_list(&g_admin_display); g_admin_display = NULL;
            clear_all_books(&g_books); set_msg("所有图书已清空！");
        } else set_msg("操作已取消。"); break;
    }
}

static void rd_dlg_result(int c) {
    switch (c) {
    case 0: { /* 借阅 */
        int r = borrow_book(g_current_reader, g_books, &g_lend_details, g_dlg_fields[0].buffer);
        if (r==1) set_msg("借阅《%s》成功！", g_dlg_fields[0].buffer);
        else if (r==-1) set_msg("借阅数量已达上限（%d本）！", g_current_reader->maxnum);
        else if (r==-2) set_msg("该书库存不足！");
        else set_msg("未找到该书！"); break;
    }
    case 1: { /* 归还 */
        int r = return_book(g_current_reader, g_books, &g_lend_details, g_dlg_fields[0].buffer);
        if (r==1) set_msg("归还《%s》成功！", g_dlg_fields[0].buffer);
        else set_msg("您未借阅该书！"); break;
    }
    case 2: /* 查找 */
        free_book_list(&g_reader_display);
        g_reader_display = find_book_by_name(g_books, g_dlg_fields[0].buffer);
        g_page_offset = 0;
        if (get_book_count(g_reader_display)==0) set_msg("未找到匹配的图书！"); break;
    case 5: { /* 改密 */
        int r = change_password(g_current_reader, g_dlg_fields[0].buffer, g_dlg_fields[1].buffer);
        if (r) { change_mishi(g_current_reader, g_dlg_fields[2].buffer); set_msg("密码修改成功！"); }
        else set_msg("原密码错误！"); break;
    }
    }
}

static void start_ad_dlg(int c) {
    g_dlg_case = c; g_dlg_role = 0;
    switch (c) {
    case 0: init_dialog("新增图书", 6);
        strcpy(g_dlg_fields[0].label,"图书类别"); strcpy(g_dlg_fields[1].label,"图书编号");
        strcpy(g_dlg_fields[2].label,"书名");       strcpy(g_dlg_fields[3].label,"作者");
        strcpy(g_dlg_fields[4].label,"价格");       strcpy(g_dlg_fields[5].label,"未借数量(库存)"); break;
    case 1: init_dialog("更改图书（留空保持不变）", 7);
        strcpy(g_dlg_fields[0].label,"原书名（必填）"); strcpy(g_dlg_fields[1].label,"新类别");
        strcpy(g_dlg_fields[2].label,"新编号");        strcpy(g_dlg_fields[3].label,"新书名");
        strcpy(g_dlg_fields[4].label,"新作者");        strcpy(g_dlg_fields[5].label,"新价格");
        strcpy(g_dlg_fields[6].label,"新未借数量"); break;
    case 2: init_dialog("删除图书（关键字+编号）", 2);
        strcpy(g_dlg_fields[0].label,"书名关键字"); strcpy(g_dlg_fields[1].label,"图书编号(0=自动)"); break;
    case 3: init_dialog("查找图书 - 模糊搜索", 1);
        strcpy(g_dlg_fields[0].label,"书名关键字"); break;
    case 5: init_dialog("确认清空所有图书？", 1);
        strcpy(g_dlg_fields[0].label,"输入 YES 确认"); break;
    }
}

static void start_rd_dlg(int c) {
    g_dlg_case = c; g_dlg_role = 1;
    switch (c) {
    case 0: init_dialog("借阅图书 - 请输入书名", 1);
        strcpy(g_dlg_fields[0].label,"书名"); break;
    case 1: init_dialog("归还图书", 1);
        strcpy(g_dlg_fields[0].label,"归还书名"); break;
    case 2: init_dialog("查找图书 - 模糊搜索", 1);
        strcpy(g_dlg_fields[0].label,"书名关键字"); break;
    case 5: init_dialog("修改密码", 3);
        strcpy(g_dlg_fields[0].label,"原密码"); g_dlg_fields[0].is_password=1;
        strcpy(g_dlg_fields[1].label,"新密码"); g_dlg_fields[1].is_password=1;
        strcpy(g_dlg_fields[2].label,"新密保答案"); break;
    }
}

static void add_snapshot(Book **list) {
    free_book_list(list); *list = NULL;
    Book *p = g_books;
    while (p) {
        Book *n = create_book_node(p->type, p->num, p->Name, p->author, p->price, p->nolend);
        n->lendnum = p->lendnum;
        if (!*list) *list = n;
        else { Book *t = *list; while (t->next) t = t->next; t->next = n; }
        p = p->next;
    }
}

static int pag_hit(int mx, int my) {
    int ty=60, rh=28, by=ty+rh+PAGE_SIZE*rh+10;
    if (my<by || my>by+28) return 0;
    if (mx>=220 && mx<=300) return -1;
    if (mx>=310 && mx<=390) return 1;
    return 0;
}

/* ==================== 统一事件处理 ==================== */

static void handle_click(int mx, int my) {
    /* 1. 对话框优先 */
    if (g_dlg_active) {
        int h = dlg_hit(mx, my);
        if (h == 1) { /* 确认 */
            g_dlg_active = 0;
            if (g_dlg_role == 0) ad_dlg_result(g_dlg_case);
            else rd_dlg_result(g_dlg_case);
            g_dlg_case = -1;
        } else if (h == -1) { /* 取消 */
            g_dlg_active = 0; g_dlg_case = -1;
        } else if (h >= 100) {
            g_dlg_focus = h - 100;
        }
        return;
    }

    /* 2. 按页面分发 */
    switch (g_page) {
    case PAGE_LOGIN: {
        /* Tab 切换按钮 */
        int cx = WIN_W/2 - 210;
        Button t1 = {cx, 110, 130, 36, "", 1};
        Button t2 = {cx+140, 110, 130, 36, "", 1};
        Button t3 = {cx+280, 110, 130, 36, "", 1};
        if (bhit(&t1, mx, my)) { g_login_tab = TAB_LOGIN; g_login_active_input = &g_login_id; return; }
        if (bhit(&t2, mx, my)) { g_login_tab = TAB_REGISTER; g_login_active_input = &g_reg_id; return; }
        if (bhit(&t3, mx, my)) { g_login_tab = TAB_FORGOT; g_login_active_input = &g_fg_id; return; }

        int ix = WIN_W/2 - 160, iy = 170;

        if (g_login_tab == TAB_LOGIN) {
            /* 点击输入框 */
            if (inp_hit(&g_login_id, mx, my)) { g_login_active_input = &g_login_id; return; }
            if (inp_hit(&g_login_pw, mx, my)) { g_login_active_input = &g_login_pw; return; }
            /* 登录按钮 */
            Button blog = {ix, iy+140, 320, 42, "", 1};
            if (bhit(&blog, mx, my)) do_login();
        } else if (g_login_tab == TAB_REGISTER) {
            if (inp_hit(&g_reg_id, mx, my)) { g_login_active_input = &g_reg_id; return; }
            if (inp_hit(&g_reg_pw, mx, my)) { g_login_active_input = &g_reg_pw; return; }
            if (inp_hit(&g_reg_name, mx, my)) { g_login_active_input = &g_reg_name; return; }
            if (inp_hit(&g_reg_mishi, mx, my)) { g_login_active_input = &g_reg_mishi; return; }
            Button breg = {ix, iy+225, 320, 42, "", 1};
            if (bhit(&breg, mx, my)) do_register();
        } else {
            if (inp_hit(&g_fg_id, mx, my)) { g_login_active_input = &g_fg_id; return; }
            if (inp_hit(&g_fg_mishi, mx, my)) { g_login_active_input = &g_fg_mishi; return; }
            if (inp_hit(&g_fg_newpw, mx, my)) { g_login_active_input = &g_fg_newpw; return; }
            Button bfg = {ix, iy+190, 320, 42, "", 1};
            if (bhit(&bfg, mx, my)) do_forgot();
        }
        /* 退出按钮 */
        { Button be = {WIN_W/2 - 50, WIN_H - 60, 100, 32, "", 1};
          if (bhit(&be, mx, my)) g_running = 0; }
        break;
    }
    case PAGE_ADMIN_PANEL: {
        /* 返回 */
        if (mx>=5 && mx<=105 && my>=WIN_H-33 && my<=WIN_H-5) {
            free_book_list(&g_admin_display); g_admin_display = NULL;
            g_page_offset = 0; g_page = PAGE_LOGIN;
            g_login_active_input = &g_login_id; return;
        }
        /* 分页 */
        if (mx>210 && g_admin_display && g_total_pages>1) {
            int dir = pag_hit(mx, my);
            if (dir==-1 && g_page_offset>0) { g_page_offset--; return; }
            if (dir==1 && g_page_offset<g_total_pages-1) { g_page_offset++; return; }
        }
        /* 侧栏按钮 */
        if (mx<10 || mx>200) return;
        int idx = (my-60)/55; if (idx<0||idx>5) return;
        switch (idx) {
            case 0: start_ad_dlg(0); break; case 1: start_ad_dlg(1); break;
            case 2: start_ad_dlg(2); break; case 3: start_ad_dlg(3); break;
            case 4: add_snapshot(&g_admin_display); g_page_offset=0; break;
            case 5: start_ad_dlg(5); break;
        }
        break;
    }
    case PAGE_READER_PANEL: {
        /* 返回 */
        if (mx>=5 && mx<=105 && my>=WIN_H-33 && my<=WIN_H-5) {
            free_book_list(&g_reader_display); g_reader_display = NULL;
            g_current_reader = NULL; g_page_offset = 0; g_page = PAGE_LOGIN;
            g_login_active_input = &g_login_id; return;
        }
        /* 分页 */
        if (mx>210 && g_reader_display && g_total_pages>1) {
            int dir = pag_hit(mx, my);
            if (dir==-1 && g_page_offset>0) { g_page_offset--; return; }
            if (dir==1 && g_page_offset<g_total_pages-1) { g_page_offset++; return; }
        }
        /* 侧栏按钮 */
        if (mx<10 || mx>200) return;
        int idx = (my-60)/55; if (idx<0||idx>5) return;
        switch (idx) {
            case 0: start_rd_dlg(0); break;
            case 1: if (g_current_reader->ld==0) set_msg("您没有借阅任何图书！"); else start_rd_dlg(1); break;
            case 2: start_rd_dlg(2); break;
            case 3: add_snapshot(&g_reader_display); g_page_offset=0; break;
            case 4: {
                free_book_list(&g_reader_display); g_reader_display = NULL;
                if (g_current_reader->ld>0) {
                    char bl[256]="";
                    for (int i=0; i<g_current_reader->ld; i++) {
                        strcat(bl, g_current_reader->borrowed[i]);
                        if (i<g_current_reader->ld-1) strcat(bl, ", ");
                    }
                    set_msg("账号:%d|姓名:%s|已借:%d/%d|书目:%s",
                            g_current_reader->id, g_current_reader->name,
                            g_current_reader->ld, g_current_reader->maxnum, bl);
                } else set_msg("账号:%d|姓名:%s|已借:%d/%d|暂无借阅",
                                g_current_reader->id, g_current_reader->name,
                                g_current_reader->ld, g_current_reader->maxnum);
                break;
            }
            case 5: start_rd_dlg(5); break;
        }
        break;
    }
    }
}

/* ==================== 窗口过程 ==================== */

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_KEYDOWN:
        if (g_dlg_active) {
            if (wp == VK_RETURN) {
                g_dlg_active = 0;
                if (g_dlg_role == 0) ad_dlg_result(g_dlg_case);
                else rd_dlg_result(g_dlg_case);
                g_dlg_case = -1;
            } else if (wp == VK_ESCAPE) {
                g_dlg_active = 0; g_dlg_case = -1;
            } else if (wp == VK_BACK) {
                dlg_key('\b');
            } else if (wp == VK_TAB) {
                g_dlg_focus = (g_dlg_focus + 1) % g_dlg_count;
            }
        } else if (g_page == PAGE_LOGIN && g_login_active_input) {
            if (wp == VK_RETURN) {
                if (g_login_tab == TAB_LOGIN) do_login();
                else if (g_login_tab == TAB_REGISTER) do_register();
                else do_forgot();
            } else if (wp == VK_BACK) {
                inp_key(g_login_active_input, '\b');
            } else if (wp == VK_TAB) {
                /* 切换输入焦点 */
                if (g_login_tab == TAB_LOGIN)
                    g_login_active_input = (g_login_active_input == &g_login_id) ? &g_login_pw : &g_login_id;
                else if (g_login_tab == TAB_REGISTER) {
                    if (g_login_active_input == &g_reg_id) g_login_active_input = &g_reg_pw;
                    else if (g_login_active_input == &g_reg_pw) g_login_active_input = &g_reg_name;
                    else if (g_login_active_input == &g_reg_name) g_login_active_input = &g_reg_mishi;
                    else g_login_active_input = &g_reg_id;
                } else {
                    if (g_login_active_input == &g_fg_id) g_login_active_input = &g_fg_mishi;
                    else if (g_login_active_input == &g_fg_mishi) g_login_active_input = &g_fg_newpw;
                    else g_login_active_input = &g_fg_id;
                }
            }
        }
        InvalidateRect(hwnd, NULL, FALSE);
        break;
    case WM_CHAR:
        if (g_dlg_active) { dlg_key((char)wp); InvalidateRect(hwnd, NULL, FALSE); }
        else if (g_page == PAGE_LOGIN && g_login_active_input) {
            inp_key(g_login_active_input, (char)wp);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    case WM_LBUTTONDOWN:
        handle_click(LOWORD(lp), HIWORD(lp));
        InvalidateRect(hwnd, NULL, FALSE);
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        HDC mdc = CreateCompatibleDC(hdc);
        HBITMAP mbm = CreateCompatibleBitmap(hdc, WIN_W, WIN_H);
        HGDIOBJ ob = SelectObject(mdc, mbm);

        HBRUSH bg = CreateSolidBrush(CLR_BG);
        RECT rc = {0, 0, WIN_W, WIN_H};
        FillRect(mdc, &rc, bg); DeleteObject(bg);

        switch (g_page) {
            case PAGE_LOGIN:       draw_login_page(mdc); break;
            case PAGE_ADMIN_PANEL: draw_admin_panel(mdc); break;
            case PAGE_READER_PANEL: draw_reader_panel(mdc); break;
        }
        if (g_dlg_active) draw_dialog(mdc);

        BitBlt(hdc, 0, 0, WIN_W, WIN_H, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, ob); DeleteObject(mbm); DeleteDC(mdc);
        EndPaint(hwnd, &ps);
        break;
    }
    case WM_DESTROY: g_running = 0; PostQuitMessage(0); break;
    case WM_TIMER: InvalidateRect(hwnd, NULL, FALSE); break;
    case WM_ERASEBKGND: return 1;
    default: return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

/* ==================== 主函数 ==================== */

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdLine, int nShow) {
    /* 加载数据 */
    g_books = read_book_from_file("book.dat");
    if (!g_books) {
        add_book(&g_books, "文学", 101, "红楼梦", "曹雪芹", 59.0f, 10);
        add_book(&g_books, "科技", 102, "C程序设计", "谭浩强", 39.0f, 15);
        add_book(&g_books, "文学", 103, "三国演义", "罗贯中", 49.0f, 8);
        add_book(&g_books, "科技", 104, "数据结构", "严蔚敏", 35.0f, 12);
        add_book(&g_books, "文学", 105, "西游记", "吴承恩", 45.0f, 10);
        add_book(&g_books, "科技", 106, "算法导论", "Thomas", 89.0f, 5);
    }
    g_readers = read_reader_from_file("reader.dat");
    g_admins = read_admin_from_file("admin.dat");
    if (!g_admins) init_default_admin(&g_admins);
    g_lend_details = read_lend_from_file("lenddetail.dat");

    /* 初始化登录页输入框 */
    init_input(&g_login_id, WIN_W/2-160, 170, 320, 34, "账号", 0);
    init_input(&g_login_pw, WIN_W/2-160, 235, 320, 34, "密码", 1);
    init_input(&g_reg_id, WIN_W/2-160, 170, 320, 34, "账号（数字）", 0);
    init_input(&g_reg_pw, WIN_W/2-160, 225, 320, 34, "密码", 1);
    init_input(&g_reg_name, WIN_W/2-160, 280, 320, 34, "姓名", 0);
    init_input(&g_reg_mishi, WIN_W/2-160, 335, 320, 34, "密保答案", 0);
    init_input(&g_fg_id, WIN_W/2-160, 170, 320, 34, "账号", 0);
    init_input(&g_fg_mishi, WIN_W/2-160, 235, 320, 34, "密保答案", 0);
    init_input(&g_fg_newpw, WIN_W/2-160, 300, 320, 34, "新密码", 1);
    g_login_active_input = &g_login_id;

    /* 注册窗口 */
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc; wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.lpszClassName = "BookMgmtWnd";
    RegisterClassA(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    HWND hwnd = CreateWindowA("BookMgmtWnd", "图书管理系统",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
        (sw-WIN_W)/2, (sh-WIN_H)/2, WIN_W, WIN_H, NULL, NULL, hInst, NULL);

    ShowWindow(hwnd, nShow);
    SetTimer(hwnd, 1, 500, NULL);

    g_font14 = mkfont(14); g_font16 = mkfont(16);
    g_font18 = mkfont(18); g_font20 = mkfont(20);
    g_font32 = mkfont(32);
    set_msg("欢迎使用图书管理系统！");

    MSG msg;
    while (g_running && GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg); DispatchMessage(&msg);
    }

    /* 保存 */
    write_book_to_file(g_books, "book.dat");
    write_reader_to_file(g_readers, "reader.dat");
    write_admin_to_file(g_admins, "admin.dat");
    write_lend_to_file(g_lend_details, "lenddetail.dat");
    free_book_list(&g_books); free_reader_list(&g_readers);
    free_admin_list(&g_admins); free_lend_list(&g_lend_details);
    free_book_list(&g_admin_display); free_book_list(&g_reader_display);
    DeleteObject(g_font14); DeleteObject(g_font16);
    DeleteObject(g_font18); DeleteObject(g_font20);
    DeleteObject(g_font32);
    return 0;
}
