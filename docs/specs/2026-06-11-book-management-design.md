# 图书管理系统 — 设计文档

> 日期：2026-06-11
> 课程：C语言程序设计进阶大作业

---

## 一、项目概述

基于 EasyX 图形库的图书管理系统，采用 C 语言开发，支持管理员（图书管理）和读者（借阅）两大角色。

### 技术选型

| 维度 | 选择 | 理由 |
|------|------|------|
| 语言 | C | 课程要求 |
| GUI | EasyX | 国内 C/C++ 教学中常用，安装简单 |
| 数据结构 | 链表 + 内嵌数组 | 图书/读者/管理员/借阅明细用链表，读者已借书名为内嵌数组 |
| 持久化 | 二进制文件 `fread/fwrite` | 课程要求，与参考模板一致 |
| 文件组织 | 3 文件：`book.h` + `book_core.c` + `book_gui.c` | 业务逻辑与 GUI 分离 |

---

## 二、文件结构

```
C进阶大作业/
├── book.h              ← 结构体定义 + 所有函数声明
├── book_core.c         ← 核心逻辑：链表操作 + 文件读写 + 业务函数
├── book_gui.c          ← EasyX GUI：窗口绘制 + 控件 + 状态机 + 交互
├── book.dat            ← 图书数据（运行时生成）
├── reader.dat          ← 读者数据（运行时生成）
├── admin.dat           ← 管理员数据（运行时生成）
└── lenddetail.dat      ← 借阅明细（运行时生成）
```

### 编译命令

```powershell
gcc -o book_mgmt.exe book_core.c book_gui.c -leasyx -lwinmm -lgdi32
```

---

## 三、数据结构定义 (`book.h`)

```c
// 图书信息（链表）
typedef struct bookdata {
    char type[20];          // 图书类别
    int  num;               // 图书编号
    char Name[50];          // 书名
    char author[50];        // 作者
    float price;            // 价格
    int  lendnum;           // 已借出数量
    int  nolend;            // 未借出数量（库存）
    struct bookdata *next;  // 链表指针
} Book;

// 读者/用户信息（链表）
typedef struct reader {
    int  id;                // 账号
    char secret[20];        // 密码
    char name[10];          // 姓名
    char mishi[11];         // 密保答案
    int  ld;                // 已借数量
    int  maxnum;            // 最大可借数量（默认5）
    char borrowed[5][50];   // 已借书名数组
    struct reader *next;    // 链表指针
} Reader;

// 管理员信息（链表）
typedef struct admin {
    int  zhanghao;          // 管理员账号
    int  mima;              // 管理员密码
    struct admin *next;     // 链表指针
} Admin;

// 借阅明细（链表）
typedef struct lenddetail {
    int  id;                // 读者账号
    char Name[50];          // 书名
    int  year, month, day;  // 借阅日期
    int  status;            // 0=未还, 1=已还
    struct lenddetail *next;
} LendDetail;
```

---

## 四、GUI 状态机 — 页面流转

```
WELCOME (主菜单)
  ├── [管理员入口] → ADMIN_LOGIN → ADMIN_PANEL
  │     ├── 新增图书 (弹窗输入表单)
  │     ├── 更改图书 (搜索→修改弹窗)
  │     ├── 删除图书 (搜索→确认弹窗)
  │     ├── 查找图书 → RESULT_PAGE (分页表格)
  │     ├── 显示所有 → RESULT_PAGE (分页表格)
  │     └── 清空所有 (确认弹窗)
  │
  ├── [读者入口] → READER_AUTH (登录 / 注册 Tab 切换)
  │     ├── 登录 → READER_PANEL
  │     └── 注册 → READER_PANEL
  │
  READER_PANEL:
  │     ├── 借阅图书
  │     ├── 归还图书 → 已借列表选择 → 确认
  │     ├── 查找图书 → RESULT_PAGE
  │     ├── 显示所有 → RESULT_PAGE
  │     ├── 个人信息 (含借阅列表)
  │     └── 修改密码 (含密保修改)
  │
  └── [退出] → 保存全部数据 → 关闭窗口
```

- 每个页面是 `draw_xxx()` + `handle_xxx_input()` 函数对
- 全局 `enum PageState` 管理当前页面

---

## 五、GUI 实现方案

### 5.1 窗口基础
- 窗口大小：900 × 700 像素
- 背景色：深蓝 `RGB(20, 30, 50)`
- 文字色：白 `RGB(255, 255, 255)`
- 按钮色：金 `RGB(200, 160, 50)`
- 强调色：青色 `RGB(0, 200, 200)`

### 5.2 自绘控件
- **按钮**：`fillrectangle` + `outtextxy` + `MOUSEMSG` 区域检测
- **输入框**：绘制矩形边框 + 键盘输入捕获 + 光标闪烁
- **表格**：循环 `line()` 绘网格 + `outtextxy()` 填文字
- **弹窗**：半透明蒙板矩形 + 居中对话框
- **分页按钮**：表格底部 "上一页 / 下一页" 按钮，每页 8 条

### 5.3 输入处理
- `MOUSEMSG` 捕获鼠标点击坐标
- 输入框激活时 `GetKeyState` / 字符捕获
- 数字输入框限定 0-9 和退格

---

## 六、核心业务函数（`book_core.c` 对外接口）

### 6.1 文件读写

| 函数 | 说明 |
|------|------|
| `Book* read_book_from_file(const char* fn)` | 从文件读取图书链表，返回头指针 |
| `int write_book_to_file(Book* head, const char* fn)` | 写图书链表到文件，返回 1 成功 |
| `Reader* read_reader_from_file(const char* fn)` | 读取读者链表 |
| `int write_reader_to_file(Reader* head, const char* fn)` | 写读者链表 |
| `Admin* read_admin_from_file(const char* fn)` | 读取管理员链表 |
| `int write_admin_to_file(Admin* head, const char* fn)` | 写管理员链表 |
| `LendDetail* read_lend_from_file(const char* fn)` | 读取借阅明细链表 |
| `int write_lend_to_file(LendDetail* head, const char* fn)` | 写借阅明细链表 |

### 6.2 图书操作

| 函数 | 说明 |
|------|------|
| `Book* add_book(Book** head, char* type, int num, char* name, ...)` | 新增图书节点 |
| `Book* find_book_by_name(Book* head, char* keyword)` | 模糊查找（strstr），返回匹配链表 |
| `int update_book(Book* head, char* name, Book new_data)` | 按书名精确匹配后修改 |
| `int delete_book(Book** head, char* name, int num)` | 精确删除，已借出时拒绝 |
| `int clear_all_books(Book** head)` | 清空全部图书 |
| `void free_book_list(Book** head)` | 释放链表内存 |

### 6.3 读者操作

| 函数 | 说明 |
|------|------|
| `Reader* register_reader(Reader** head, int id, char* pw, ...)` | 注册（检查账号唯一性） |
| `Reader* reader_login(Reader* head, int id, char* pw)` | 登录验证，返回指针或 NULL |
| `int borrow_book(Reader* r, Book* b_head, LendDetail** ld_head, char* book_name)` | 借阅 |
| `int return_book(Reader* r, Book* b_head, LendDetail** ld_head, char* book_name)` | 归还 |
| `int change_password(Reader* r, char* old_pw, char* new_pw)` | 修改密码 |
| `int change_mishi(Reader* r, char* new_mishi)` | 修改密保 |

### 6.4 管理员操作

| 函数 | 说明 |
|------|------|
| `Admin* admin_login(Admin* head, int id, int pw)` | 管理员登录验证 |
| `void init_default_admin(Admin** head)` | 初始化默认管理员（账号 1001，密码 123456） |

### 6.5 通用工具

| 函数 | 说明 |
|------|------|
| `int get_book_count(Book* head)` | 统计图书总数 |
| `int get_reader_count(Reader* head)` | 统计读者总数 |
| `Book* copy_book_list(Book* head)` | 浅拷贝链表（用于搜索结果显示） |

---

## 七、业务规则

| 规则 | 说明 |
|------|------|
| 借阅上限 | 每人最多 5 本（`maxnum = 5`） |
| 删除保护 | `lendnum > 0` 时不可删除图书 |
| 登录锁定 | 密码连续错误 3 次，锁定 1 分钟 |
| 密保找回 | 锁定后可通过密保验证重置密码 |
| 分页 | 每页 8 条记录 |
| 模糊查找 | `strstr()` 匹配书名子串，不区分大小写 |
| 类别管理 | 新增图书时类别可自由输入（`char[20]`） |
| 借阅日期 | 借书时自动记录当前系统日期 |

---

## 八、界面布局示意

### 主菜单

```
┌──────────────────────────────────────────────┐
│                                              │
│           📚 图 书 管 理 系 统               │
│                                              │
│        ┌──────────────┐                      │
│        │  管理员入口   │                      │
│        └──────────────┘                      │
│        ┌──────────────┐                      │
│        │  读者入口     │                      │
│        └──────────────┘                      │
│        ┌──────────────┐                      │
│        │  退出系统     │                      │
│        └──────────────┘                      │
│                                              │
└──────────────────────────────────────────────┘
```

### 管理员/读者面板

```
┌──────────────────────────────────────────────┐
│  图书管理系统 — 管理员              [返回]    │
├────────────────────┬─────────────────────────┤
│                    │                         │
│  ┌──────────────┐  │                         │
│  │  新增图书    │  │    结果 / 表格区域       │
│  └──────────────┘  │                         │
│  ┌──────────────┐  │    (点击功能按钮后       │
│  │  更改图书    │  │     在此显示结果)        │
│  └──────────────┘  │                         │
│  ┌──────────────┐  │                         │
│  │  删除图书    │  │                         │
│  └──────────────┘  │                         │
│  ┌──────────────┐  │                         │
│  │  查找图书    │  │                         │
│  └──────────────┘  │                         │
│  ┌──────────────┐  │                         │
│  │  显示所有    │  │                         │
│  └──────────────┘  │                         │
│  ┌──────────────┐  │                         │
│  │  清空所有    │  │                         │
│  └──────────────┘  │                         │
│                    │                         │
├────────────────────┴─────────────────────────┤
│  状态提示信息...                             │
└──────────────────────────────────────────────┘
```

---

## 九、开发顺序

1. `book.h` — 结构体 + 函数声明
2. `book_core.c` — 链表操作 + 文件读写 + 业务函数
3. `book_gui.c` — 窗口初始化 + 主菜单 + 状态机框架
4. `book_gui.c` — 管理员相关页面（登录→面板→各功能弹窗）
5. `book_gui.c` — 读者相关页面（登录/注册→面板→各功能弹窗）
6. 测试 + 修复 + 报告

---

## 十、报告结构（Markdown）

按文档模板要求，包含以下章节：

1. 系统概述（项目背景、主要功能、系统特点）
2. 系统总体设计（功能模块图、数据结构、文件读写）
3. 函数详细设计（登录、图书管理、读者借阅、文件操作）
4. 系统功能实现效果（运行截图+说明）
5. 总结与展望
6. 附录（完整源代码）
