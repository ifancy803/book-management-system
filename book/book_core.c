#include "book.h"

/* ==================== 全局数据 ==================== */
Book       *g_books        = NULL;
Reader     *g_readers      = NULL;
Admin      *g_admins       = NULL;
LendDetail *g_lend_details = NULL;

/* ==================== 工具函数 ==================== */

/* 获取当前日期 */
void get_current_date(int *year, int *month, int *day) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    *year  = t->tm_year + 1900;
    *month = t->tm_mon + 1;
    *day   = t->tm_mday;
}

/* 字符串转小写 */
void str_tolower(char *dst, const char *src) {
    while (*src) {
        char c = *src;
        *dst++ = (c >= 'A' && c <= 'Z') ? c + 32 : c;
        src++;
    }
    *dst = '\0';
}

/* 模糊查找：haystack 中是否包含 needle（不区分大小写） */
int str_contains(const char *haystack, const char *needle) {
    if (*needle == '\0') return 1;
    char hlw[200], nldw[200];
    str_tolower(hlw, haystack);
    str_tolower(nldw, needle);
    return strstr(hlw, nldw) != NULL;
}

/* ==================== 图书 —— 文件读写 ==================== */

Book* read_book_from_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) return NULL;

    int count = 0;
    fread(&count, sizeof(int), 1, fp);
    if (count <= 0) { fclose(fp); return NULL; }

    Book *head = NULL, *tail = NULL;
    for (int i = 0; i < count; i++) {
        Book *node = (Book*)malloc(sizeof(Book));
        node->next = NULL;
        fread(node, sizeof(Book) - sizeof(Book*), 1, fp);
        if (head == NULL) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }
    fclose(fp);
    return head;
}

int write_book_to_file(Book *head, const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) return 0;

    int count = get_book_count(head);
    fwrite(&count, sizeof(int), 1, fp);

    Book *p = head;
    while (p != NULL) {
        fwrite(p, sizeof(Book) - sizeof(Book*), 1, fp);
        p = p->next;
    }
    fclose(fp);
    return 1;
}

/* ==================== 读者 —— 文件读写 ==================== */

Reader* read_reader_from_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) return NULL;

    int count = 0;
    fread(&count, sizeof(int), 1, fp);
    if (count <= 0) { fclose(fp); return NULL; }

    Reader *head = NULL, *tail = NULL;
    for (int i = 0; i < count; i++) {
        Reader *node = (Reader*)malloc(sizeof(Reader));
        node->next = NULL;
        fread(node, sizeof(Reader) - sizeof(Reader*), 1, fp);
        if (head == NULL) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }
    fclose(fp);
    return head;
}

int write_reader_to_file(Reader *head, const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) return 0;

    int count = 0;
    Reader *p = head;
    while (p) { count++; p = p->next; }

    fwrite(&count, sizeof(int), 1, fp);
    p = head;
    while (p != NULL) {
        fwrite(p, sizeof(Reader) - sizeof(Reader*), 1, fp);
        p = p->next;
    }
    fclose(fp);
    return 1;
}

/* ==================== 管理员 —— 文件读写 ==================== */

Admin* read_admin_from_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) return NULL;

    int count = 0;
    fread(&count, sizeof(int), 1, fp);
    if (count <= 0) { fclose(fp); return NULL; }

    Admin *head = NULL, *tail = NULL;
    for (int i = 0; i < count; i++) {
        Admin *node = (Admin*)malloc(sizeof(Admin));
        node->next = NULL;
        fread(node, sizeof(Admin) - sizeof(Admin*), 1, fp);
        if (head == NULL) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }
    fclose(fp);
    return head;
}

int write_admin_to_file(Admin *head, const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) return 0;

    int count = 0;
    Admin *p = head;
    while (p) { count++; p = p->next; }

    fwrite(&count, sizeof(int), 1, fp);
    p = head;
    while (p != NULL) {
        fwrite(p, sizeof(Admin) - sizeof(Admin*), 1, fp);
        p = p->next;
    }
    fclose(fp);
    return 1;
}

/* ==================== 借阅明细 —— 文件读写 ==================== */

LendDetail* read_lend_from_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) return NULL;

    int count = 0;
    fread(&count, sizeof(int), 1, fp);
    if (count <= 0) { fclose(fp); return NULL; }

    LendDetail *head = NULL, *tail = NULL;
    for (int i = 0; i < count; i++) {
        LendDetail *node = (LendDetail*)malloc(sizeof(LendDetail));
        node->next = NULL;
        fread(node, sizeof(LendDetail) - sizeof(LendDetail*), 1, fp);
        if (head == NULL) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }
    fclose(fp);
    return head;
}

int write_lend_to_file(LendDetail *head, const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) return 0;

    int count = 0;
    LendDetail *p = head;
    while (p) { count++; p = p->next; }

    fwrite(&count, sizeof(int), 1, fp);
    p = head;
    while (p != NULL) {
        fwrite(p, sizeof(LendDetail) - sizeof(LendDetail*), 1, fp);
        p = p->next;
    }
    fclose(fp);
    return 1;
}

/* ==================== 图书操作 ==================== */

Book* create_book_node(const char *type, int num, const char *name,
                        const char *author, float price, int nolend) {
    Book *node = (Book*)malloc(sizeof(Book));
    if (node == NULL) return NULL;
    node->next = NULL;
    strcpy(node->type, type);
    node->num = num;
    strcpy(node->Name, name);
    strcpy(node->author, author);
    node->price = price;
    node->lendnum = 0;
    node->nolend = nolend;
    return node;
}

int add_book(Book **head, const char *type, int num, const char *name,
              const char *author, float price, int nolend) {
    Book *node = create_book_node(type, num, name, author, price, nolend);
    if (node == NULL) return 0;

    if (*head == NULL) {
        *head = node;
    } else {
        Book *p = *head;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
    return 1;
}

Book* find_book_by_name(Book *head, const char *keyword) {
    Book *result = NULL, *tail = NULL;
    Book *p = head;
    while (p != NULL) {
        if (str_contains(p->Name, keyword)) {
            Book *copy = create_book_node(p->type, p->num, p->Name,
                                          p->author, p->price, p->nolend);
            copy->lendnum = p->lendnum;
            if (copy) {
                if (result == NULL) result = tail = copy;
                else { tail->next = copy; tail = copy; }
            }
        }
        p = p->next;
    }
    return result;
}

Book* find_book_by_name_exact(Book *head, const char *name) {
    Book *p = head;
    while (p != NULL) {
        if (strcmp(p->Name, name) == 0) return p;
        p = p->next;
    }
    return NULL;
}

Book* find_book_by_num(Book *head, int num) {
    Book *p = head;
    while (p != NULL) {
        if (p->num == num) return p;
        p = p->next;
    }
    return NULL;
}

int update_book(Book *head, const char *name, const char *new_type,
                int new_num, const char *new_name, const char *new_author,
                float new_price, int new_nolend) {
    Book *book = find_book_by_name_exact(head, name);
    if (book == NULL) return 0;

    strcpy(book->type, new_type);
    book->num = new_num;
    strcpy(book->Name, new_name);
    strcpy(book->author, new_author);
    book->price = new_price;
    book->nolend = new_nolend;
    return 1;
}

int delete_book(Book **head, const char *name, int num) {
    Book *prev = NULL, *p = *head;
    while (p != NULL) {
        if (strcmp(p->Name, name) == 0 && p->num == num) {
            if (p->lendnum > 0) return -1;  /* 有借出，不可删除 */
            if (prev == NULL) {
                *head = p->next;
            } else {
                prev->next = p->next;
            }
            free(p);
            return 1;
        }
        prev = p;
        p = p->next;
    }
    return 0;  /* 未找到 */
}

int clear_all_books(Book **head) {
    free_book_list(head);
    return 1;
}

void free_book_list(Book **head) {
    Book *p = *head;
    while (p != NULL) {
        Book *tmp = p;
        p = p->next;
        free(tmp);
    }
    *head = NULL;
}

int get_book_count(Book *head) {
    int count = 0;
    Book *p = head;
    while (p) { count++; p = p->next; }
    return count;
}

/* ==================== 读者操作 ==================== */

Reader* create_reader_node(int id, const char *secret, const char *name,
                            const char *mishi) {
    Reader *node = (Reader*)malloc(sizeof(Reader));
    if (node == NULL) return NULL;
    node->next = NULL;
    node->id = id;
    strcpy(node->secret, secret);
    strcpy(node->name, name);
    strcpy(node->mishi, mishi);
    node->ld = 0;
    node->maxnum = MAX_BORROW;
    memset(node->borrowed, 0, sizeof(node->borrowed));
    node->login_fails = 0;
    node->lock_until = 0;
    return node;
}

int register_reader(Reader **head, int id, const char *secret,
                     const char *name, const char *mishi) {
    /* 检查账号唯一性 */
    Reader *p = *head;
    while (p != NULL) {
        if (p->id == id) return -1;
        p = p->next;
    }

    Reader *node = create_reader_node(id, secret, name, mishi);
    if (node == NULL) return 0;

    if (*head == NULL) {
        *head = node;
    } else {
        p = *head;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
    return 1;
}

Reader* reader_login(Reader *head, int id, const char *secret) {
    Reader *p = head;
    while (p != NULL) {
        if (p->id == id) break;
        p = p->next;
    }
    if (p == NULL) return NULL;  /* 账号不存在 */

    /* 检查是否被锁定 */
    if (p->lock_until > 0) {
        if (time(NULL) < p->lock_until) return (Reader*)-1;  /* 已锁定 */
        p->login_fails = 0;
        p->lock_until = 0;
    }

    if (strcmp(p->secret, secret) == 0) {
        p->login_fails = 0;
        p->lock_until = 0;
        return p;
    }

    /* 密码错误 */
    p->login_fails++;
    if (p->login_fails >= MAX_LOGIN_ATTEMPTS) {
        p->lock_until = time(NULL) + LOCK_TIME;
    }
    return NULL;
}

int borrow_book(Reader *r, Book *b_head, LendDetail **ld_head,
                 const char *book_name) {
    if (r->ld >= r->maxnum) return -1;   /* 已达借阅上限 */

    Book *book = find_book_by_name_exact(b_head, book_name);
    if (book == NULL) return 0;           /* 书不存在 */
    if (book->nolend <= 0) return -2;    /* 无库存 */

    /* 更新图书库存 */
    book->lendnum++;
    book->nolend--;

    /* 更新读者借阅记录 */
    strcpy(r->borrowed[r->ld], book_name);
    r->ld++;

    /* 添加借阅明细 */
    add_lend_detail(ld_head, r->id, book_name);

    return 1;
}

int return_book(Reader *r, Book *b_head, LendDetail **ld_head,
                 const char *book_name) {
    /* 检查是否借过这本书 */
    int found = -1;
    for (int i = 0; i < r->ld; i++) {
        if (strcmp(r->borrowed[i], book_name) == 0) {
            found = i;
            break;
        }
    }
    if (found == -1) return 0;  /* 未借过此书 */

    /* 更新图书库存 */
    Book *book = find_book_by_name_exact(b_head, book_name);
    if (book) {
        book->lendnum--;
        book->nolend++;
    }

    /* 更新读者记录 */
    for (int i = found; i < r->ld - 1; i++) {
        strcpy(r->borrowed[i], r->borrowed[i + 1]);
    }
    r->borrowed[r->ld - 1][0] = '\0';
    r->ld--;

    /* 更新借阅明细状态 */
    update_lend_status(*ld_head, r->id, book_name);

    return 1;
}

int change_password(Reader *r, const char *old_pw, const char *new_pw) {
    if (strcmp(r->secret, old_pw) != 0) return 0;
    strcpy(r->secret, new_pw);
    return 1;
}

int change_mishi(Reader *r, const char *new_mishi) {
    strcpy(r->mishi, new_mishi);
    return 1;
}

void free_reader_list(Reader **head) {
    Reader *p = *head;
    while (p != NULL) {
        Reader *tmp = p;
        p = p->next;
        free(tmp);
    }
    *head = NULL;
}

/* ==================== 管理员操作 ==================== */

Admin* admin_login(Admin *head, int id, int pw) {
    Admin *p = head;
    while (p != NULL) {
        if (p->zhanghao == id && p->mima == pw) return p;
        p = p->next;
    }
    return NULL;
}

void init_default_admin(Admin **head) {
    /* 默认管理员: 账号 1001, 密码 123456 */
    Admin *node = (Admin*)malloc(sizeof(Admin));
    node->zhanghao = 1001;
    node->mima = 123456;
    node->next = NULL;
    *head = node;
}

void free_admin_list(Admin **head) {
    Admin *p = *head;
    while (p != NULL) {
        Admin *tmp = p;
        p = p->next;
        free(tmp);
    }
    *head = NULL;
}

/* ==================== 借阅明细操作 ==================== */

int add_lend_detail(LendDetail **head, int id, const char *book_name) {
    LendDetail *node = (LendDetail*)malloc(sizeof(LendDetail));
    if (node == NULL) return 0;
    node->next = NULL;
    node->id = id;
    strcpy(node->book_name, book_name);
    get_current_date(&node->year, &node->month, &node->day);
    node->status = 0;  /* 未还 */

    if (*head == NULL) {
        *head = node;
    } else {
        LendDetail *p = *head;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
    return 1;
}

int update_lend_status(LendDetail *head, int id, const char *book_name) {
    LendDetail *p = head;
    while (p != NULL) {
        if (p->id == id && strcmp(p->book_name, book_name) == 0 && p->status == 0) {
            p->status = 1;
            return 1;
        }
        p = p->next;
    }
    return 0;
}

void free_lend_list(LendDetail **head) {
    LendDetail *p = *head;
    while (p != NULL) {
        LendDetail *tmp = p;
        p = p->next;
        free(tmp);
    }
    *head = NULL;
}
