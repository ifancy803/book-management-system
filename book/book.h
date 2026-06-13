#ifndef BOOK_H
#define BOOK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

/* ==================== 常量定义 ==================== */
#define MAX_BORROW 5            /* 最大可借数量 */
#define MAX_BORROWED_LIST 5     /* 已借书名数组大小 */
#define PAGE_SIZE 8             /* 分页每页条数 */
#define MAX_LOGIN_ATTEMPTS 3    /* 登录最大尝试次数 */
#define LOCK_TIME 60            /* 锁定时间（秒） */

/* ==================== 结构体定义 ==================== */

/* 图书信息（链表） */
typedef struct bookdata {
    char type[20];              /* 图书类别 */
    int  num;                   /* 图书编号 */
    char Name[50];              /* 书名 */
    char author[50];            /* 作者 */
    float price;                /* 价格 */
    int  lendnum;               /* 已借出数量 */
    int  nolend;                /* 未借出数量 */
    struct bookdata *next;      /* 链表指针 */
} Book;

/* 读者/用户信息（链表） */
typedef struct reader {
    int  id;                    /* 账号 */
    char secret[20];            /* 密码 */
    char name[10];              /* 姓名 */
    char mishi[11];             /* 密保答案 */
    int  ld;                    /* 已借数量 */
    int  maxnum;                /* 最大可借数量 */
    char borrowed[5][50];       /* 已借书名数组 */
    int  login_fails;           /* 登录失败次数 */
    time_t lock_until;          /* 锁定截止时间 */
    struct reader *next;        /* 链表指针 */
} Reader;

/* 管理员信息（链表） */
typedef struct admin {
    int  zhanghao;              /* 管理员账号 */
    int  mima;                  /* 管理员密码 */
    struct admin *next;         /* 链表指针 */
} Admin;

/* 借阅明细（链表） */
typedef struct lenddetail {
    int  id;                    /* 读者账号 */
    char book_name[50];         /* 书名 */
    int  year, month, day;      /* 借阅日期 */
    int  status;                /* 0=未还, 1=已还 */
    struct lenddetail *next;
} LendDetail;

/* ==================== 全局数据指针 ==================== */
extern Book       *g_books;
extern Reader     *g_readers;
extern Admin      *g_admins;
extern LendDetail *g_lend_details;

/* ==================== 文件读写函数 ==================== */
Book*       read_book_from_file(const char *filename);
int         write_book_to_file(Book *head, const char *filename);

Reader*     read_reader_from_file(const char *filename);
int         write_reader_to_file(Reader *head, const char *filename);

Admin*      read_admin_from_file(const char *filename);
int         write_admin_to_file(Admin *head, const char *filename);

LendDetail* read_lend_from_file(const char *filename);
int         write_lend_to_file(LendDetail *head, const char *filename);

/* ==================== 图书操作函数 ==================== */
Book*   create_book_node(const char *type, int num, const char *name,
                         const char *author, float price, int nolend);
int     add_book(Book **head, const char *type, int num, const char *name,
                 const char *author, float price, int nolend);
Book*   find_book_by_name(Book *head, const char *keyword);
Book*   find_book_by_name_exact(Book *head, const char *name);
Book*   find_book_by_num(Book *head, int num);
int     update_book(Book *head, const char *name, const char *new_type,
                    int new_num, const char *new_name, const char *new_author,
                    float new_price, int new_nolend);
int     delete_book(Book **head, const char *name, int num);
int     clear_all_books(Book **head);
void    free_book_list(Book **head);
int     get_book_count(Book *head);

/* ==================== 读者操作函数 ==================== */
Reader* create_reader_node(int id, const char *secret, const char *name,
                           const char *mishi);
int     register_reader(Reader **head, int id, const char *secret,
                        const char *name, const char *mishi);
Reader* reader_login(Reader *head, int id, const char *secret);
int     borrow_book(Reader *r, Book *b_head, LendDetail **ld_head,
                    const char *book_name);
int     return_book(Reader *r, Book *b_head, LendDetail **ld_head,
                    const char *book_name);
int     change_password(Reader *r, const char *old_pw, const char *new_pw);
int     change_mishi(Reader *r, const char *new_mishi);
void    free_reader_list(Reader **head);

/* ==================== 管理员操作函数 ==================== */
Admin*  admin_login(Admin *head, int id, int pw);
void    init_default_admin(Admin **head);
void    free_admin_list(Admin **head);

/* ==================== 借阅明细操作函数 ==================== */
int     add_lend_detail(LendDetail **head, int id, const char *book_name);
int     update_lend_status(LendDetail *head, int id, const char *book_name);
void    free_lend_list(LendDetail **head);

/* ==================== 工具函数 ==================== */
void    get_current_date(int *year, int *month, int *day);
void    str_tolower(char *dst, const char *src);
int     str_contains(const char *haystack, const char *needle);

#endif /* BOOK_H */
