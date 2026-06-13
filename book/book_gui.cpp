#include <graphics.h>
#include <stdarg.h>
extern "C" {
#include "book.h"
}

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "shell32.lib")

/* ==================== 浅色风颜色 ==================== */
#define CLR_BG           RGB(240, 242, 245)
#define CLR_CARD         RGB(255, 255, 255)
#define CLR_TEXT         RGB(33,  33,  33)
#define CLR_TEXT_SEC     RGB(117, 117, 117)
#define CLR_PRIMARY      RGB(25,  118, 210)
#define CLR_PRIMARY_LT   RGB(227, 242, 253)
#define CLR_PRIMARY_DK   RGB(21,  101, 192)
#define CLR_BORDER       RGB(224, 224, 224)
#define CLR_INPUT_BG     RGB(245, 245, 245)
#define CLR_INPUT_FOCUS  RGB(25,  118, 210)
#define CLR_ROW_ALT      RGB(250, 250, 250)
#define CLR_TABLE_HEAD   RGB(227, 242, 253)
#define CLR_GREEN        RGB(67,  160, 71)
#define CLR_RED          RGB(229, 57,  53)
#define CLR_OVERLAY      RGB(0,   0,   0)

#define WIN_W  900
#define WIN_H  700

/* ==================== 页面状态 ==================== */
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

static InlineInput g_login_id, g_login_pw;
static InlineInput g_reg_id, g_reg_pw, g_reg_name, g_reg_mishi;
static InlineInput g_fg_id, g_fg_mishi, g_fg_newpw;
static InlineInput *g_login_active_input = NULL;

#define MAX_DLG_FIELDS 8
typedef struct {
    int x, y, w, h;
    char label[32]; char buffer[64]; int is_password;
} InputField;
static int         g_dlg_active = 0;
static char        g_dlg_title[64];
static char        g_dlg_msg[512];
static InputField  g_dlg_fields[MAX_DLG_FIELDS];
static int         g_dlg_count = 0, g_dlg_focus = 0;
static int         g_dlg_case = -1, g_dlg_role = 0;

static int   g_page_offset = 0, g_total_pages = 1;
static Book *g_admin_display = NULL, *g_reader_display = NULL;

static char g_msg[256]; static int g_msg_timer;

/* ==================== IME 字符队列（线程安全单线程）==================== */
#define CHARQ_SIZE 128
static char g_charq[CHARQ_SIZE];
static int  g_charq_head = 0, g_charq_tail = 0;


static void charq_put(char c) {
    int nxt = (g_charq_tail + 1) % CHARQ_SIZE;
    if (nxt != g_charq_head) { g_charq[g_charq_tail] = c; g_charq_tail = nxt; }
}

static int charq_get(char *c) {
    if (g_charq_head == g_charq_tail) return 0;
    *c = g_charq[g_charq_head];
    g_charq_head = (g_charq_head + 1) % CHARQ_SIZE;
    return 1;
}

/* 原窗口过程（EasyX 内部） */
static WNDPROC g_old_wndproc = NULL;

static LRESULT CALLBACK SubWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_IME_CHAR) {
        if (wp & 0xFF00) { charq_put((wp >> 8) & 0xFF); charq_put(wp & 0xFF); }
        else              charq_put(wp & 0xFF);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    return CallWindowProc(g_old_wndproc, hwnd, msg, wp, lp);
}

/* ==================== EasyX 绘图辅助 ==================== */

static void set_font(int sz) {
    settextstyle(sz, 0, _T("宋体"));
}

static void set_font_bold(int sz) {
    settextstyle(sz, 0, _T("宋体"), 0, 0, FW_BOLD, FALSE, FALSE, FALSE);
}

/* 圆角矩形 */
static void fill_rr(int x1, int y1, int x2, int y2, int r, COLORREF c) {
    setfillcolor(c); setlinecolor(c);
    solidroundrect(x1, y1, x2, y2, r, r);
}

/* 圆角矩形 + 边框 */
static void fill_rr_border(int x1, int y1, int x2, int y2, int r, COLORREF fill, COLORREF border) {
    setfillcolor(fill); solidroundrect(x1, y1, x2, y2, r, r);
    setlinecolor(border); setfillcolor(border);
    roundrect(x1, y1, x2, y2, r, r);
}

/* 文本居中 */
static void draw_center(const char *t, int x, int y, int w, int h, COLORREF c) {
    settextcolor(c); setbkmode(TRANSPARENT);
    RECT rc = {x, y, x + w, y + h};
    drawtext(_T(t), &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

/* 文本左对齐 */
static void draw_left(const char *t, int x, int y, int w, int h, COLORREF c) {
    settextcolor(c); setbkmode(TRANSPARENT);
    RECT rc = {x + 4, y, x + w, y + h};
    drawtext(_T(t), &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

/* 按钮 */
static void draw_btn(Button *b) {
    COLORREF bg = b->enabled ? CLR_PRIMARY : RGB(189, 189, 189);
    fill_rr(b->x, b->y, b->x + b->w, b->y + b->h, 6, bg);
    set_font(17);
    draw_center(b->text, b->x, b->y, b->w, b->h, RGB(255, 255, 255));
}

static int bhit(Button *b, int mx, int my) {
    return b->enabled && mx >= b->x && mx <= b->x + b->w && my >= b->y && my <= b->y + b->h;
}

/* ==================== 内嵌输入框 ==================== */

static void init_input(InlineInput *inp, int x, int y, int w, int h,
                       const char *label, int is_pw) {
    inp->x = x; inp->y = y; inp->w = w; inp->h = h;
    strcpy(inp->label, label); inp->is_password = is_pw;
    inp->active = 0; memset(inp->buffer, 0, sizeof(inp->buffer));
}

static void draw_inline_input(InlineInput *f) {
    int is_active = (f == g_login_active_input);
    set_font(14); settextcolor(CLR_TEXT_SEC); setbkmode(TRANSPARENT);
    outtextxy(f->x, f->y - 22, _T(f->label));
    COLORREF bg = is_active ? RGB(255, 255, 255) : CLR_INPUT_BG;
    COLORREF bd = is_active ? CLR_INPUT_FOCUS : CLR_BORDER;
    fill_rr_border(f->x, f->y, f->x + f->w, f->y + f->h, 5, bg, bd);

    char d[64] = {0};
    if (f->is_password) { int l = (int)strlen(f->buffer); for (int i = 0; i < l && i < 31; i++) d[i] = '*'; }
    else strcpy(d, f->buffer);
    set_font(15); draw_left(d, f->x, f->y + 2, f->w - 6, f->h - 4, CLR_TEXT);

    if (is_active && ((GetTickCount() / 500) % 2 == 0)) {
        int tw = textwidth(_T(d));
        setlinecolor(CLR_TEXT);
        line(f->x + 6 + tw, f->y + 5, f->x + 6 + tw, f->y + f->h - 5);
    }
}

static int inp_hit(InlineInput *f, int mx, int my) {
    return mx >= f->x && mx <= f->x + f->w && my >= f->y && my <= f->y + f->h;
}

static void inp_key(InlineInput *f, char ch) {
    int len = (int)strlen(f->buffer);
    if (ch == '\b') { if (len > 0) f->buffer[--len] = '\0'; }
    else if ((unsigned char)ch >= 32 && len < 60) { f->buffer[len++] = ch; f->buffer[len] = '\0'; }
}

/* ==================== 对话框 ==================== */

static void init_dialog(const char *title, int n) {
    g_dlg_active = 1; g_dlg_focus = 0; g_dlg_count = n;
    strcpy(g_dlg_title, title); g_dlg_msg[0] = '\0';
    for (int i = 0; i < n; i++) memset(g_dlg_fields[i].buffer, 0, sizeof(g_dlg_fields[i].buffer));
}

static void draw_dialog(void) {
    int dw = 520;
    int dh = (g_dlg_count == 0 && g_dlg_msg[0]) ? 320 : (60 + g_dlg_count * 55 + 50);
    int dx = (WIN_W - dw) / 2, dy = (WIN_H - dh) / 2;

    /* 半透明遮罩 */
    setfillcolor(CLR_OVERLAY); solidrectangle(0, 0, WIN_W, WIN_H);

    /* 卡片 */
    fill_rr(dx, dy, dx + dw, dy + dh, 12, CLR_CARD);

    /* 标题 */
    set_font_bold(20); draw_center(g_dlg_title, dx + 10, dy + 12, dw - 20, 30, CLR_PRIMARY);

    /* 分割线 */
    setlinecolor(CLR_BORDER); line(dx + 20, dy + 48, dx + dw - 20, dy + 48);

    /* 消息模式 */
    if (g_dlg_count == 0 && g_dlg_msg[0]) {
        set_font(15); settextcolor(CLR_TEXT); setbkmode(TRANSPARENT);
        RECT mr = {dx + 20, dy + 55, dx + dw - 20, dy + dh - 55};
        drawtext(_T(g_dlg_msg), &mr, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
    }

    for (int i = 0; i < g_dlg_count; i++) {
        InputField *f = &g_dlg_fields[i];
        f->x = dx + 30; f->y = dy + 55 + i * 55; f->w = dw - 60; f->h = 30;
        set_font(14); settextcolor(CLR_TEXT_SEC); setbkmode(TRANSPARENT);
        outtextxy(f->x, f->y - 22, _T(f->label));
        COLORREF bg = (i == g_dlg_focus) ? RGB(255, 255, 255) : CLR_INPUT_BG;
        COLORREF bd = (i == g_dlg_focus) ? CLR_INPUT_FOCUS : CLR_BORDER;
        fill_rr_border(f->x, f->y, f->x + f->w, f->y + f->h, 5, bg, bd);

        char d[64] = {0};
        if (f->is_password) { int l = (int)strlen(f->buffer); for (int i = 0; i < l && i < 31; i++) d[i] = '*'; }
        else strcpy(d, f->buffer);
        set_font(15); draw_left(d, f->x, f->y + 2, f->w - 6, f->h - 4, CLR_TEXT);

        if (i == g_dlg_focus && ((GetTickCount() / 500) % 2 == 0)) {
            int tw = textwidth(_T(d));
            setlinecolor(CLR_TEXT);
            line(f->x + 6 + tw, f->y + 5, f->x + 6 + tw, f->y + f->h - 5);
        }
    }

    /* 确认/取消按钮 */
    int by = dy + dh - 42;
    if (g_dlg_count == 0) {
        Button ok = {dx + dw / 2 - 50, by, 100, 32, "确定", 1};
        draw_btn(&ok);
    } else {
        Button ok = {dx + dw / 2 - 115, by, 100, 32, "确认", 1};
        Button cc = {dx + dw / 2 + 15,  by, 100, 32, "取消", 1};
        draw_btn(&ok); draw_btn(&cc);
    }
}

static int dlg_hit(int mx, int my) {
    int dw = 520, dh = (g_dlg_count == 0 && g_dlg_msg[0]) ? 320 : (60 + g_dlg_count * 55 + 50);
    int dx = (WIN_W - dw) / 2, dy = (WIN_H - dh) / 2;
    int by = dy + dh - 42;
    if (g_dlg_count == 0) {
        if (mx >= dx + dw / 2 - 50 && mx <= dx + dw / 2 + 50 && my >= by && my <= by + 32) return 1;
        return 0;
    }
    if (mx >= dx + dw / 2 - 115 && mx <= dx + dw / 2 - 115 + 100 && my >= by && my <= by + 32) return 1;
    if (mx >= dx + dw / 2 + 15 && mx <= dx + dw / 2 + 15 + 100 && my >= by && my <= by + 32) return -1;
    for (int i = 0; i < g_dlg_count; i++)
        if (mx >= g_dlg_fields[i].x && mx <= g_dlg_fields[i].x + g_dlg_fields[i].w &&
            my >= g_dlg_fields[i].y && my <= g_dlg_fields[i].y + g_dlg_fields[i].h) return i + 100;
    return 0;
}

static void dlg_key(char ch) {
    InputField *f = &g_dlg_fields[g_dlg_focus];
    int len = (int)strlen(f->buffer);
    if (ch == '\b') { if (len > 0) f->buffer[--len] = '\0'; }
    else if ((unsigned char)ch >= 32 && len < 60) { f->buffer[len++] = ch; f->buffer[len] = '\0'; }
}

/* ==================== 消息 / 结果弹窗 ==================== */
static void set_msg(const char *fmt, ...) {
    va_list a; va_start(a, fmt); vsprintf(g_msg, fmt, a); va_end(a);
    g_msg_timer = 180;
}

/* 延迟动作：在结果弹窗关闭后执行 */
static int  g_defer_page = -1;    /* 要切换到的页面，-1=不切换 */
static int  g_defer_act  = 0;     /* 额外动作：1=注册后切登录 2=忘记密码后切登录 */

static void show_result(const char *title, const char *fmt, ...) {
    va_list a; va_start(a, fmt); vsprintf(g_msg, fmt, a); va_end(a);
    init_dialog(title, 0);
    strcpy(g_dlg_msg, g_msg);
    g_dlg_case = 99; g_dlg_role = 0;
}

/* ==================== 页头 / 状态栏 ==================== */
static void draw_header(const char *title) {
    fill_rr(0, 0, WIN_W, 44, 0, CLR_CARD);
    setlinecolor(CLR_PRIMARY); setfillcolor(CLR_PRIMARY);
    solidrectangle(0, 43, WIN_W, 44);
    set_font_bold(18); settextcolor(CLR_PRIMARY); setbkmode(TRANSPARENT);
    char b[128]; sprintf(b, "  图书管理系统 - %s", title);
    outtextxy(10, 11, _T(b));
}

static void draw_status(void) {
    fill_rr(0, WIN_H - 24, WIN_W, WIN_H, 0, CLR_CARD);
    setlinecolor(CLR_BORDER); line(0, WIN_H - 25, WIN_W, WIN_H - 25);
    if (g_msg_timer > 0) {
        set_font(14); draw_left(g_msg, 15, WIN_H - 22, 600, 18, CLR_TEXT_SEC);
        g_msg_timer--;
    }
}

/* ==================== 表格 ==================== */
static void draw_table(Book *list, int page) {
    int tx = 205, ty = 60, cw[7] = {70, 65, 110, 75, 60, 55, 55}, rh = 28;
    const char *hd[] = {"类别", "编号", "书名", "作者", "价格", "已借", "未借"};
    int t = 0; Book *p = list; while (p) { t++; p = p->next; }
    g_total_pages = (t + PAGE_SIZE - 1) / PAGE_SIZE; if (g_total_pages < 1) g_total_pages = 1;
    if (page >= g_total_pages) page = g_total_pages - 1; if (page < 0) page = 0;

    char b[128]; sprintf(b, "第 %d / %d 页", page + 1, g_total_pages);
    settextcolor(CLR_TEXT_SEC); set_font(15); setbkmode(TRANSPARENT);
    outtextxy(tx, 22, _T(b));

    /* 表头 */
    int xp = tx;
    for (int i = 0; i < 7; i++) {
        fill_rr(xp, ty, xp + cw[i], ty + rh, 3, CLR_TABLE_HEAD);
        set_font_bold(14); draw_center(hd[i], xp, ty, cw[i], rh, CLR_PRIMARY);
        xp += cw[i];
    }

    /* 数据行 */
    p = list;
    for (int s = 0; s < page * PAGE_SIZE && p; s++) p = p->next;
    for (int r = 0; r < PAGE_SIZE; r++) {
        if (!p) break;
        int ry = ty + rh + r * rh;
        COLORREF bg = (r % 2 == 0) ? CLR_CARD : CLR_ROW_ALT;
        xp = tx;
        for (int i = 0; i < 7; i++) {
            fill_rr(xp, ry, xp + cw[i], ry + rh, 2, bg);
            char c[64];
            switch (i) {
                case 0: sprintf(c, "%s", p->type); break;
                case 1: sprintf(c, "%d", p->num); break;
                case 2: sprintf(c, "%s", p->Name); break;
                case 3: sprintf(c, "%s", p->author); break;
                case 4: sprintf(c, "%.1f", p->price); break;
                case 5: sprintf(c, "%d", p->lendnum); break;
                case 6: sprintf(c, "%d", p->nolend); break;
            }
            set_font(15); draw_center(c, xp, ry, cw[i], rh, CLR_TEXT);
            xp += cw[i];
        }
        p = p->next;
    }

    /* 分页按钮 */
    if (g_total_pages > 1) {
        int by = ty + rh + PAGE_SIZE * rh + 10;
        Button bp = {tx, by, 80, 28, "上一页", page > 0};
        Button bn = {tx + 90, by, 80, 28, "下一页", page < g_total_pages - 1};
        draw_btn(&bp); draw_btn(&bn);
    }
}

/* ==================== 登录页 ==================== */
static void draw_login_page(void) {
    /* 背景 */
    setfillcolor(CLR_BG); solidrectangle(0, 0, WIN_W, WIN_H);

    /* 白色卡片 */
    int cx = WIN_W / 2 - 210, cy = 80, cw = 420, ch = 500;
    fill_rr(cx, cy, cx + cw, cy + ch, 12, CLR_CARD);
    setlinecolor(CLR_BORDER); setfillcolor(CLR_CARD);
    roundrect(cx, cy, cx + cw, cy + ch, 12, 12);

    /* 标题 */
    set_font_bold(26); draw_center("图书管理系统", cx, cy + 30, cw, 45, CLR_PRIMARY);
    set_font(14); draw_center("Library Management System", cx, cy + 70, cw, 20, CLR_TEXT_SEC);

    /* Tab */
    int tw = cw / 3;
    const char *tab_names[] = {"登录", "注册", "忘记密码"};
    for (int i = 0; i < 3; i++) {
        int tx = cx + i * tw, tyy = cy + 105;
        if (g_login_tab == i) {
            setfillcolor(CLR_PRIMARY_LT); solidroundrect(tx, tyy, tx + tw, tyy + 36, 6, 6);
            set_font_bold(15); draw_center(tab_names[i], tx, tyy, tw, 36, CLR_PRIMARY);
        } else {
            set_font(15); draw_center(tab_names[i], tx, tyy, tw, 36, CLR_TEXT_SEC);
        }
    }
    setlinecolor(CLR_BORDER); line(cx + 20, cy + 142, cx + cw - 20, cy + 142);

    /* 输入区 Y 偏移 */
    int iy = cy + 160, ix = cx + 30, iw = cw - 60;

    if (g_login_tab == TAB_LOGIN) {
        g_login_id.x = ix; g_login_id.y = iy; g_login_id.w = iw; g_login_id.h = 34;
        g_login_pw.x = ix; g_login_pw.y = iy + 65; g_login_pw.w = iw; g_login_pw.h = 34;
        draw_inline_input(&g_login_id); draw_inline_input(&g_login_pw);
        Button blog = {ix, iy + 140, iw, 40, "登 录", 1};
        draw_btn(&blog);
    } else if (g_login_tab == TAB_REGISTER) {
        g_reg_id.x = ix; g_reg_id.y = iy; g_reg_id.w = iw; g_reg_id.h = 34;
        g_reg_pw.x = ix; g_reg_pw.y = iy + 55; g_reg_pw.w = iw; g_reg_pw.h = 34;
        g_reg_name.x = ix; g_reg_name.y = iy + 110; g_reg_name.w = iw; g_reg_name.h = 34;
        g_reg_mishi.x = ix; g_reg_mishi.y = iy + 165; g_reg_mishi.w = iw; g_reg_mishi.h = 34;
        draw_inline_input(&g_reg_id); draw_inline_input(&g_reg_pw);
        draw_inline_input(&g_reg_name); draw_inline_input(&g_reg_mishi);
        Button breg = {ix, iy + 230, iw, 40, "注 册", 1};
        draw_btn(&breg);
    } else {
        g_fg_id.x = ix; g_fg_id.y = iy; g_fg_id.w = iw; g_fg_id.h = 34;
        g_fg_mishi.x = ix; g_fg_mishi.y = iy + 65; g_fg_mishi.w = iw; g_fg_mishi.h = 34;
        g_fg_newpw.x = ix; g_fg_newpw.y = iy + 130; g_fg_newpw.w = iw; g_fg_newpw.h = 34;
        draw_inline_input(&g_fg_id); draw_inline_input(&g_fg_mishi); draw_inline_input(&g_fg_newpw);
        Button bfg = {ix, iy + 195, iw, 40, "重置密码", 1};
        draw_btn(&bfg);
    }

    Button bexit = {cx + cw / 2 - 40, cy + ch - 45, 80, 28, "退出", 1};
    draw_btn(&bexit);
    draw_status();
}

/* ==================== 面板页 ==================== */
static void draw_panel(const char *title, Button *btns, int cnt, Book *display, const char *info) {
    setfillcolor(CLR_BG); solidrectangle(0, 0, WIN_W, WIN_H);
    draw_header(title);

    /* 白色侧栏 */
    fill_rr(0, 44, 195, WIN_H - 24, 0, CLR_CARD);
    setlinecolor(CLR_BORDER); line(196, 44, 196, WIN_H - 24);

    for (int i = 0; i < cnt; i++) {
        btns[i].x = 10; btns[i].y = 60 + i * 48;
        btns[i].w = 175; btns[i].h = 40;
        draw_btn(&btns[i]);
    }

    /* 返回登录按钮 */
    Button bk = {10, 600, 175, 40, "返回登录", 1};
    draw_btn(&bk);

    if (info) { set_font(14); draw_left(info, 205, 48, 600, 20, CLR_TEXT_SEC); }
    if (display) draw_table(display, g_page_offset);
    else { set_font(18); draw_center("请选择左侧功能按钮", 300, 280, 500, 40, CLR_TEXT_SEC); }

    draw_status();
}

static void draw_admin_panel(void) {
    Button btns[] = {
        {0, 0, 0, 0, "新增图书", 1}, {0, 0, 0, 0, "更改图书", 1},
        {0, 0, 0, 0, "删除图书", 1}, {0, 0, 0, 0, "查找图书", 1},
        {0, 0, 0, 0, "显示所有", 1}, {0, 0, 0, 0, "清空所有", 1},
    };
    draw_panel("管理员", btns, 6, g_admin_display, NULL);
}

static void draw_reader_panel(void) {
    char hdr[64]; sprintf(hdr, "读者 - %s", g_current_reader ? g_current_reader->name : "");
    Button btns[] = {
        {0, 0, 0, 0, "借阅图书", 1}, {0, 0, 0, 0, "归还图书", 1},
        {0, 0, 0, 0, "查找图书", 1}, {0, 0, 0, 0, "显示所有", 1},
        {0, 0, 0, 0, "个人信息", 1}, {0, 0, 0, 0, "修改密码", 1},
    };
    char info[128] = "";
    if (g_current_reader)
        sprintf(info, "账号: %d | 已借: %d / %d", g_current_reader->id,
                g_current_reader->ld, g_current_reader->maxnum);
    draw_panel(hdr, btns, 6, g_reader_display, info);
}

/* ==================== 登录页业务 ==================== */
static void do_login(void) {
    int id = atoi(g_login_id.buffer);
    Admin *a = admin_login(g_admins, id, atoi(g_login_pw.buffer));
    if (a) {
        show_result("登录成功", "管理员登录成功！");
        g_defer_page = PAGE_ADMIN_PANEL; g_page_offset = 0; return;
    }
    Reader *r = reader_login(g_readers, id, g_login_pw.buffer);
    if (r == (Reader *)-1) show_result("登录失败", "账号已被锁定，请等待或使用密保找回！");
    else if (r) {
        g_current_reader = r;
        show_result("登录成功", "登录成功！欢迎 %s！", r->name);
        g_page_offset = 0; g_defer_page = PAGE_READER_PANEL;
    }
    else show_result("登录失败", "账号或密码错误！");
    memset(g_login_pw.buffer, 0, sizeof(g_login_pw.buffer));
}

static void do_register(void) {
    int id = atoi(g_reg_id.buffer);
    int ret = register_reader(&g_readers, id, g_reg_pw.buffer, g_reg_name.buffer, g_reg_mishi.buffer);
    if (ret == 1) {
        show_result("注册成功", "注册成功！请点击确定后登录。");
        g_defer_act = 1;
    } else if (ret == -1) show_result("注册失败", "该账号已存在！");
    else show_result("注册失败", "注册失败！");
    memset(g_reg_pw.buffer, 0, sizeof(g_reg_pw.buffer));
}

static void do_forgot(void) {
    int id = atoi(g_fg_id.buffer);
    Reader *p = g_readers;
    while (p) { if (p->id == id) break; p = p->next; }
    if (p && strcmp(p->mishi, g_fg_mishi.buffer) == 0) {
        strcpy(p->secret, g_fg_newpw.buffer); p->login_fails = 0; p->lock_until = 0;
        show_result("密码重置", "密保验证成功，密码已重置！");
        g_defer_act = 2;
    } else show_result("验证失败", "账号不存在或密保答案错误！");
    memset(g_fg_mishi.buffer, 0, sizeof(g_fg_mishi.buffer));
    memset(g_fg_newpw.buffer, 0, sizeof(g_fg_newpw.buffer));
}

/* ==================== 对话框业务 ==================== */
static void ad_dlg_result(int c) {
    switch (c) {
    case 0:
        add_book(&g_books, g_dlg_fields[0].buffer, atoi(g_dlg_fields[1].buffer),
                 g_dlg_fields[2].buffer, g_dlg_fields[3].buffer,
                 (float)atof(g_dlg_fields[4].buffer), atoi(g_dlg_fields[5].buffer));
        show_result("添加成功", "图书《%s》添加成功！", g_dlg_fields[2].buffer); break;
    case 1: {
        Book *b = find_book_by_name_exact(g_books, g_dlg_fields[0].buffer);
        if (!b) { show_result("修改失败", "未找到《%s》！", g_dlg_fields[0].buffer); break; }
        if (strlen(g_dlg_fields[1].buffer) > 0) strcpy(b->type, g_dlg_fields[1].buffer);
        if (strlen(g_dlg_fields[2].buffer) > 0) b->num = atoi(g_dlg_fields[2].buffer);
        if (strlen(g_dlg_fields[3].buffer) > 0) strcpy(b->Name, g_dlg_fields[3].buffer);
        if (strlen(g_dlg_fields[4].buffer) > 0) strcpy(b->author, g_dlg_fields[4].buffer);
        if (strlen(g_dlg_fields[5].buffer) > 0) b->price = (float)atof(g_dlg_fields[5].buffer);
        if (strlen(g_dlg_fields[6].buffer) > 0) b->nolend = atoi(g_dlg_fields[6].buffer);
        show_result("修改成功", "图书信息修改成功！"); break;
    }
    case 2: {
        char *kw = g_dlg_fields[0].buffer; int dn = atoi(g_dlg_fields[1].buffer);
        Book *m = find_book_by_name(g_books, kw); int cnt = get_book_count(m);
        if (cnt == 0) { show_result("删除失败", "未找到匹配的图书！"); free_book_list(&m); break; }
        if (cnt == 1) {
            if (m->lendnum > 0) show_result("删除失败", "《%s》有借出记录，无法删除！", m->Name);
            else { delete_book(&g_books, m->Name, m->num); show_result("删除成功", "图书《%s》已删除！", m->Name); }
        } else {
            if (dn <= 0) { show_result("删除失败", "找到 %d 条匹配，请输入编号精确删除！", cnt); free_book_list(&m); break; }
            Book *mb = find_book_by_num(g_books, dn);
            if (mb && str_contains(mb->Name, kw)) {
                if (mb->lendnum > 0) show_result("删除失败", "《%s》有借出记录，无法删除！", mb->Name);
                else { delete_book(&g_books, mb->Name, mb->num); show_result("删除成功", "图书《%s》已删除！", mb->Name); }
            } else show_result("删除失败", "未找到匹配编号的图书！");
        }
        free_book_list(&m); break;
    }
    case 3:
        free_book_list(&g_admin_display);
        g_admin_display = find_book_by_name(g_books, g_dlg_fields[0].buffer);
        g_page_offset = 0;
        if (get_book_count(g_admin_display) == 0) set_msg("未找到匹配的图书！"); break;
    case 5:
        if (strcmp(g_dlg_fields[0].buffer, "YES") == 0) {
            free_book_list(&g_admin_display); g_admin_display = NULL;
            clear_all_books(&g_books); show_result("清空成功", "所有图书已清空！");
        } else show_result("操作取消", "操作已取消。"); break;
    }
}

static void rd_dlg_result(int c) {
    switch (c) {
    case 0: {
        int r = borrow_book(g_current_reader, g_books, &g_lend_details, g_dlg_fields[0].buffer);
        if (r == 1) show_result("借阅成功", "借阅《%s》成功！", g_dlg_fields[0].buffer);
        else if (r == -1) show_result("借阅失败", "借阅数量已达上限（%d 本）！", g_current_reader->maxnum);
        else if (r == -2) show_result("借阅失败", "该书库存不足！");
        else show_result("借阅失败", "未找到该书！"); break;
    }
    case 1: {
        int r = return_book(g_current_reader, g_books, &g_lend_details, g_dlg_fields[0].buffer);
        if (r == 1) show_result("归还成功", "归还《%s》成功！", g_dlg_fields[0].buffer);
        else show_result("归还失败", "您未借阅该书！"); break;
    }
    case 2:
        free_book_list(&g_reader_display);
        g_reader_display = find_book_by_name(g_books, g_dlg_fields[0].buffer);
        g_page_offset = 0;
        if (get_book_count(g_reader_display) == 0) set_msg("未找到匹配的图书！"); break;
    case 5: {
        int r = change_password(g_current_reader, g_dlg_fields[0].buffer, g_dlg_fields[1].buffer);
        if (r) { change_mishi(g_current_reader, g_dlg_fields[2].buffer); show_result("修改成功", "密码修改成功！"); }
        else show_result("修改失败", "原密码错误！"); break;
    }
    case 6: break;
    }
}

static void start_ad_dlg(int c) {
    g_dlg_case = c; g_dlg_role = 0;
    switch (c) {
    case 0: init_dialog("新增图书", 6);
        strcpy(g_dlg_fields[0].label, "图书类别"); strcpy(g_dlg_fields[1].label, "图书编号");
        strcpy(g_dlg_fields[2].label, "书名");     strcpy(g_dlg_fields[3].label, "作者");
        strcpy(g_dlg_fields[4].label, "价格");     strcpy(g_dlg_fields[5].label, "未借数量(库存)"); break;
    case 1: init_dialog("更改图书（留空保持不变）", 7);
        strcpy(g_dlg_fields[0].label, "原书名（必填）"); strcpy(g_dlg_fields[1].label, "新类别");
        strcpy(g_dlg_fields[2].label, "新编号");         strcpy(g_dlg_fields[3].label, "新书名");
        strcpy(g_dlg_fields[4].label, "新作者");         strcpy(g_dlg_fields[5].label, "新价格");
        strcpy(g_dlg_fields[6].label, "新未借数量"); break;
    case 2: init_dialog("删除图书（关键字 + 编号）", 2);
        strcpy(g_dlg_fields[0].label, "书名关键字"); strcpy(g_dlg_fields[1].label, "图书编号(0=自动)"); break;
    case 3: init_dialog("查找图书 - 模糊搜索", 1);
        strcpy(g_dlg_fields[0].label, "书名关键字"); break;
    case 5: init_dialog("确认清空所有图书？", 1);
        strcpy(g_dlg_fields[0].label, "输入 YES 确认"); break;
    }
}

static void start_rd_dlg(int c) {
    g_dlg_case = c; g_dlg_role = 1;
    switch (c) {
    case 0: init_dialog("借阅图书 - 请输入书名", 1);
        strcpy(g_dlg_fields[0].label, "书名"); break;
    case 1: init_dialog("归还图书", 1);
        strcpy(g_dlg_fields[0].label, "归还书名"); break;
    case 2: init_dialog("查找图书 - 模糊搜索", 1);
        strcpy(g_dlg_fields[0].label, "书名关键字"); break;
    case 5: init_dialog("修改密码", 3);
        strcpy(g_dlg_fields[0].label, "原密码"); g_dlg_fields[0].is_password = 1;
        strcpy(g_dlg_fields[1].label, "新密码"); g_dlg_fields[1].is_password = 1;
        strcpy(g_dlg_fields[2].label, "新密保答案"); break;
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
    int ty = 60, rh = 28, by = ty + rh + PAGE_SIZE * rh + 10;
    if (my < by || my > by + 28) return 0;
    if (mx >= 205 && mx <= 285) return -1;
    if (mx >= 295 && mx <= 375) return 1;
    return 0;
}

/* ==================== 事件处理 ==================== */

static void handle_click(int mx, int my) {
    if (g_dlg_active) {
        int h = dlg_hit(mx, my);
        if (h == 1) {
            g_dlg_active = 0;
            int saved_case = g_dlg_case;
            g_dlg_case = -1;
            if (saved_case == 99) {
                /* 结果弹窗关闭，执行延迟动作 */
                if (g_defer_act == 1) {
                    g_login_tab = TAB_LOGIN;
                    strcpy(g_login_id.buffer, g_reg_id.buffer);
                    memset(g_login_pw.buffer, 0, sizeof(g_login_pw.buffer));
                    g_login_active_input = &g_login_pw;
                } else if (g_defer_act == 2) {
                    g_login_tab = TAB_LOGIN;
                    strcpy(g_login_id.buffer, g_fg_id.buffer);
                    g_login_active_input = &g_login_pw;
                }
                g_defer_act = 0;
                if (g_defer_page >= 0) {
                    g_page = (PageState)g_defer_page;
                    g_page_offset = 0;
                    g_defer_page = -1;
                }
                return;
            }
            if (g_dlg_role == 0) ad_dlg_result(saved_case);
            else rd_dlg_result(saved_case);
        } else if (h == -1) { g_dlg_active = 0; g_dlg_case = -1; g_defer_page = -1; g_defer_act = 0; }
        else if (h >= 100) g_dlg_focus = h - 100;
        return;
    }

    switch (g_page) {
    case PAGE_LOGIN: {
        int cx = WIN_W / 2 - 210, cy = 80, cw = 420, ch = 500;
        int tw = cw / 3;
        int tx, tyy;
        tx = cx + 0 * tw; tyy = cy + 105;
        if (mx >= tx && mx <= tx + tw && my >= tyy && my <= tyy + 36) { g_login_tab = TAB_LOGIN; g_login_active_input = &g_login_id; return; }
        tx = cx + 1 * tw; tyy = cy + 105;
        if (mx >= tx && mx <= tx + tw && my >= tyy && my <= tyy + 36) { g_login_tab = TAB_REGISTER; g_login_active_input = &g_reg_id; return; }
        tx = cx + 2 * tw; tyy = cy + 105;
        if (mx >= tx && mx <= tx + tw && my >= tyy && my <= tyy + 36) { g_login_tab = TAB_FORGOT; g_login_active_input = &g_fg_id; return; }

        int ix = cx + 30, iy = cy + 160, iw = cw - 60;

        if (g_login_tab == TAB_LOGIN) {
            if (inp_hit(&g_login_id, mx, my)) { g_login_active_input = &g_login_id; return; }
            if (inp_hit(&g_login_pw, mx, my)) { g_login_active_input = &g_login_pw; return; }
            Button blog = {ix, iy + 140, iw, 40, "", 1};
            if (bhit(&blog, mx, my)) do_login();
        } else if (g_login_tab == TAB_REGISTER) {
            if (inp_hit(&g_reg_id, mx, my)) { g_login_active_input = &g_reg_id; return; }
            if (inp_hit(&g_reg_pw, mx, my)) { g_login_active_input = &g_reg_pw; return; }
            if (inp_hit(&g_reg_name, mx, my)) { g_login_active_input = &g_reg_name; return; }
            if (inp_hit(&g_reg_mishi, mx, my)) { g_login_active_input = &g_reg_mishi; return; }
            Button breg = {ix, iy + 230, iw, 40, "", 1};
            if (bhit(&breg, mx, my)) do_register();
        } else {
            if (inp_hit(&g_fg_id, mx, my)) { g_login_active_input = &g_fg_id; return; }
            if (inp_hit(&g_fg_mishi, mx, my)) { g_login_active_input = &g_fg_mishi; return; }
            if (inp_hit(&g_fg_newpw, mx, my)) { g_login_active_input = &g_fg_newpw; return; }
            Button bfg = {ix, iy + 195, iw, 40, "", 1};
            if (bhit(&bfg, mx, my)) do_forgot();
        }
        { Button be = {cx + cw / 2 - 40, cy + ch - 45, 80, 28, "", 1};
          if (bhit(&be, mx, my)) g_running = 0; }
        break;
    }
    case PAGE_ADMIN_PANEL: {
        if (mx >= 10 && mx <= 185 && my >= 600 && my <= 640) {
            free_book_list(&g_admin_display); g_admin_display = NULL;
            g_page_offset = 0; g_page = PAGE_LOGIN; g_login_active_input = &g_login_id; return;
        }
        if (mx > 196 && g_admin_display && g_total_pages > 1) {
            int dir = pag_hit(mx, my);
            if (dir == -1 && g_page_offset > 0) { g_page_offset--; return; }
            if (dir == 1 && g_page_offset < g_total_pages - 1) { g_page_offset++; return; }
        }
        if (mx < 10 || mx > 185) return;
        int idx = (my - 60) / 48; if (idx < 0 || idx > 5) return;
        switch (idx) {
            case 0: start_ad_dlg(0); break; case 1: start_ad_dlg(1); break;
            case 2: start_ad_dlg(2); break; case 3: start_ad_dlg(3); break;
            case 4: add_snapshot(&g_admin_display); g_page_offset = 0; break;
            case 5: start_ad_dlg(5); break;
        }
        break;
    }
    case PAGE_READER_PANEL: {
        if (mx >= 10 && mx <= 185 && my >= 600 && my <= 640) {
            free_book_list(&g_reader_display); g_reader_display = NULL;
            g_current_reader = NULL; g_page_offset = 0; g_page = PAGE_LOGIN;
            g_login_active_input = &g_login_id; return;
        }
        if (mx > 196 && g_reader_display && g_total_pages > 1) {
            int dir = pag_hit(mx, my);
            if (dir == -1 && g_page_offset > 0) { g_page_offset--; return; }
            if (dir == 1 && g_page_offset < g_total_pages - 1) { g_page_offset++; return; }
        }
        if (mx < 10 || mx > 185) return;
        int idx = (my - 60) / 48; if (idx < 0 || idx > 5) return;
        switch (idx) {
            case 0: start_rd_dlg(0); break;
            case 1: if (g_current_reader->ld == 0) show_result("提示", "您没有借阅任何图书！"); else start_rd_dlg(1); break;
            case 2: start_rd_dlg(2); break;
            case 3: add_snapshot(&g_reader_display); g_page_offset = 0; break;
            case 4: {
                free_book_list(&g_reader_display); g_reader_display = NULL;
                init_dialog("读者个人信息", 0); g_dlg_case = 6; g_dlg_role = 1;
                if (g_current_reader->ld > 0) {
                    char bl[256] = "";
                    for (int i = 0; i < g_current_reader->ld; i++) {
                        strcat(bl, g_current_reader->borrowed[i]);
                        if (i < g_current_reader->ld - 1) strcat(bl, ", ");
                    }
                    sprintf(g_dlg_msg, "账号: %d\n姓名: %s\n已借数量: %d/%d\n\n已借书目:\n%s",
                            g_current_reader->id, g_current_reader->name,
                            g_current_reader->ld, g_current_reader->maxnum, bl);
                } else {
                    sprintf(g_dlg_msg, "账号: %d\n姓名: %s\n已借数量: %d/%d\n\n暂无借阅记录",
                            g_current_reader->id, g_current_reader->name,
                            g_current_reader->ld, g_current_reader->maxnum);
                }
                break;
            }
            case 5: start_rd_dlg(5); break;
        }
        break;
    }
    }
}

static void handle_key(int vk) {
    if (g_dlg_active) {
        if (vk == VK_RETURN) {
            g_dlg_active = 0;
            int saved_case = g_dlg_case;
            g_dlg_case = -1;
            if (saved_case == 99) {
                if (g_defer_act == 1) {
                    g_login_tab = TAB_LOGIN;
                    strcpy(g_login_id.buffer, g_reg_id.buffer);
                    memset(g_login_pw.buffer, 0, sizeof(g_login_pw.buffer));
                    g_login_active_input = &g_login_pw;
                } else if (g_defer_act == 2) {
                    g_login_tab = TAB_LOGIN;
                    strcpy(g_login_id.buffer, g_fg_id.buffer);
                    g_login_active_input = &g_login_pw;
                }
                g_defer_act = 0;
                if (g_defer_page >= 0) {
                    g_page = (PageState)g_defer_page;
                    g_page_offset = 0;
                    g_defer_page = -1;
                }
                return;
            }
            if (g_dlg_role == 0) ad_dlg_result(saved_case);
            else rd_dlg_result(saved_case);
        } else if (vk == VK_ESCAPE) { g_dlg_active = 0; g_dlg_case = -1; g_defer_page = -1; g_defer_act = 0; }
        else if (vk == VK_TAB) { g_dlg_focus = (g_dlg_focus + 1) % g_dlg_count; }
        else if (vk == VK_BACK) { dlg_key('\b'); }
    } else if (g_page == PAGE_LOGIN && g_login_active_input) {
        if (vk == VK_RETURN) {
            if (g_login_tab == TAB_LOGIN) do_login();
            else if (g_login_tab == TAB_REGISTER) do_register();
            else do_forgot();
        } else if (vk == VK_BACK) {
            inp_key(g_login_active_input, '\b');
        } else if (vk == VK_TAB) {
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
    init_input(&g_login_id, 0, 0, 0, 34, "账号", 0);
    init_input(&g_login_pw, 0, 0, 0, 34, "密码", 1);
    init_input(&g_reg_id, 0, 0, 0, 34, "账号（数字）", 0);
    init_input(&g_reg_pw, 0, 0, 0, 34, "密码", 1);
    init_input(&g_reg_name, 0, 0, 0, 34, "姓名", 0);
    init_input(&g_reg_mishi, 0, 0, 0, 34, "密保答案", 0);
    init_input(&g_fg_id, 0, 0, 0, 34, "账号", 0);
    init_input(&g_fg_mishi, 0, 0, 0, 34, "密保答案", 0);
    init_input(&g_fg_newpw, 0, 0, 0, 34, "新密码", 1);
    g_login_active_input = &g_login_id;

    /* 创建 EasyX 窗口 */
    initgraph(WIN_W, WIN_H);
    HWND hwnd = GetHWnd();
    SetWindowTextA(hwnd, "图书管理系统");

    /* 子类化窗口过程以捕获 IME 输入 */
    g_old_wndproc = (WNDPROC)SetWindowLongPtrA(hwnd, GWLP_WNDPROC, (LONG_PTR)SubWndProc);

    set_msg("欢迎使用图书管理系统！");

    /* 主循环 */
    ExMessage msg;
    BeginBatchDraw();
    while (g_running) {
        /* 处理消息 */
        while (peekmessage(&msg, EM_MOUSE | EM_KEY)) {
            if (msg.message == WM_LBUTTONDOWN) handle_click(msg.x, msg.y);
            else if (msg.message == WM_KEYDOWN) handle_key(msg.vkcode);
        }

        /* 处理 IME 字符队列 */
        char ch;
        while (charq_get(&ch)) {
            if (ch == '\b') { handle_key(VK_BACK); continue; }
            if (g_dlg_active) dlg_key(ch);
            else if (g_page == PAGE_LOGIN && g_login_active_input) inp_key(g_login_active_input, ch);
        }

        /* 绘制 */
        cleardevice();
        switch (g_page) {
            case PAGE_LOGIN:       draw_login_page(); break;
            case PAGE_ADMIN_PANEL: draw_admin_panel(); break;
            case PAGE_READER_PANEL: draw_reader_panel(); break;
        }
        if (g_dlg_active) draw_dialog();
        FlushBatchDraw();
        Sleep(16);
    }
    EndBatchDraw();

    /* 保存数据 */
    write_book_to_file(g_books, "book.dat");
    write_reader_to_file(g_readers, "reader.dat");
    write_admin_to_file(g_admins, "admin.dat");
    write_lend_to_file(g_lend_details, "lenddetail.dat");
    free_book_list(&g_books); free_reader_list(&g_readers);
    free_admin_list(&g_admins); free_lend_list(&g_lend_details);
    free_book_list(&g_admin_display); free_book_list(&g_reader_display);

    /* 恢复窗口过程 */
    SetWindowLongPtrA(hwnd, GWLP_WNDPROC, (LONG_PTR)g_old_wndproc);
    closegraph();
    return 0;
}
