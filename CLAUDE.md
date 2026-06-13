# 图书管理系统 — 项目 CLAUDE.md

> **语言规则：与用户的所有沟通必须使用中文，包括任何工具中的提示文字。**

## 项目概述

基于 EasyX 图形库的图书管理系统，C/C++ 混合开发（逻辑层 C，GUI 层 C++），支持管理员（图书管理）和读者（借阅）两大角色。这是 C 语言程序设计进阶大作业。

### 技术栈

| 维度     | 选择                                                |
| -------- | --------------------------------------------------- |
| 逻辑语言 | C                                                   |
| GUI 语言 | C++（EasyX 需要 C++ 编译）                          |
| GUI      | EasyX（ANSI 版 `EasyXa.lib`，封装 Win32 GDI）     |
| 数据结构 | 单向链表                                            |
| 持久化   | 二进制文件 `fread/fwrite`                         |
| 编译     | Visual Studio 2022 (MSVC) — 也可用 MinGW GCC       |

---

## 文件架构

```
C/
├── CLAUDE.md              ← 本文件（项目上下文）
├── book/                  ← 最终提交版本（3 文件结构）
│   ├── book.h             ← 结构体定义 + 所有函数声明
│   ├── book_core.c        ← 核心逻辑：链表操作 + 文件读写 + 业务函数
│   ├── book_gui.cpp        ← EasyX GUI（C++）：窗口 + 控件 + 状态机 + 交互
│   ├── book_mgmt.exe      ← 编译产物
│   ├── book.dat           ← 图书数据（运行时生成）
│   ├── reader.dat         ← 读者数据（运行时生成）
│   ├── admin.dat          ← 管理员数据（运行时生成）
│   └── lenddetail.dat     ← 借阅明细（运行时生成）
├── docs/specs/
│   ├── 2026-06-11-book-management-design.md  ← 原始设计文档
│   └── 2026-06-14-easyx-ui-redesign.md     ← EasyX UI 美化设计
├── 数组方式程序参考模板/    ← 模板1：数组方式（控制台）
│   └── zy_array.cpp
├── 链表方式程序参考模板/    ← 模板2：链表方式（控制台）
│   └── zy_link.cpp
└── 提交报告/               ← 作业报告文档
    ├── 图书管理系统报告.md
    ├── C语言程序设计进阶大作业模板_图书管理系统.docx
    └── 图书管理系统报告_填充版.docx
```

### 编译命令

**方式 1（推荐）：Visual Studio 2022 开发者命令提示符**

打开「Developer Command Prompt for VS 2022」或「x64 Native Tools Command Prompt for VS 2022」，然后：

```powershell
cd f:\A-2026\课程\C\book
cl book_core.c book_gui.cpp EasyXa.lib user32.lib gdi32.lib winmm.lib shell32.lib
```

**方式 2：MinGW GCC（使用 EasyX for MinGW）**

```powershell
cd f:\A-2026\课程\C\book
g++ -o book_mgmt.exe book_core.c book_gui.cpp -leasyx -lwinmm -lgdi32 -lshell32
```

### 开发流程（重要）

1. C 是编译型语言，**每次修改代码后必须重新编译**才能生效
2. 执行 `cl book_core.c book_gui.c user32.lib gdi32.lib winmm.lib`
3. 没有警告/错误后，运行 `book_mgmt.exe` 测试
4. 所有修改 → 编译 → 测试，缺一不可

---

## 代码模块说明

### `book.h` — 头文件

**结构体定义：**

- `Book` — 图书节点（类型、编号、书名、作者、价格、已借/未借数量、`next` 指针）
- `Reader` — 读者节点（账号、密码、姓名、密保、已借数量、最大可借、已借书名数组、登录失败次数、锁定时间、`next` 指针）
- `Admin` — 管理员节点（账号、密码、`next` 指针）
- `LendDetail` — 借阅明细节点（读者账号、书名、借阅日期、状态 0/1、`next` 指针）

**全局数据指针（extern）：**

- `g_books` / `g_readers` / `g_admins` / `g_lend_details`

**常量：**

- `MAX_BORROW = 5` — 每人最多借 5 本
- `PAGE_SIZE = 8` — 表格每页 8 条
- `MAX_LOGIN_ATTEMPTS = 3` — 登录最大尝试次数
- `LOCK_TIME = 60` — 锁定时间（秒）

### `book_core.c` — 核心业务逻辑

**文件读写（模板模式：先写/读 count，再循环写/读节点，跳过指针成员）：**

- `read_book_from_file()` / `write_book_to_file()`
- `read_reader_from_file()` / `write_reader_to_file()`
- `read_admin_from_file()` / `write_admin_to_file()`
- `read_lend_from_file()` / `write_lend_to_file()`

**图书操作：**

- `create_book_node()` — 创建图书节点
- `add_book()` — 尾部追加
- `find_book_by_name()` — 模糊搜索（`strstr` 不区分大小写），返回新链表（浅拷贝结果）
- `find_book_by_name_exact()` — 精确匹配
- `find_book_by_num()` — 按编号查找
- `update_book()` — 精确匹配后修改
- `delete_book()` — 精确删除，`lendnum > 0` 时拒绝（返回 -1）
- `clear_all_books()` / `free_book_list()`
- `get_book_count()` — 统计节点数

**读者操作：**

- `create_reader_node()` / `register_reader()` — 注册（检查账号唯一性，重复返回 -1）
- `reader_login()` — 登录验证，锁定返回 `(Reader*)-1`，成功返回指针，失败返回 NULL
- `borrow_book()` — 借阅（检查上限 -1、库存 -2、书存在性 0）
- `return_book()` — 归还
- `change_password()` / `change_mishi()` — 修改密码/密保

**管理员操作：**

- `admin_login()` — 登录验证
- `init_default_admin()` — 初始化默认管理员（`1001 / 123456`）

**借阅明细操作：**

- `add_lend_detail()` — 添加明细（自动记录当前日期）
- `update_lend_status()` — 更新状态为已还

**工具函数：**

- `get_current_date()` — 获取系统日期
- `str_tolower()` / `str_contains()` — 不区分大小写模糊匹配

### `book_gui.cpp` — GUI 层

**窗口：** 900×700 像素，浅灰背景 `#F0F2F5`，白色卡片布局

**EasyX 核心用法：**

**页面状态机：**

```
LOGIN (登录页：登录/注册/忘记密码 Tab)
  ├── 管理员登录 → ADMIN_PANEL
  └── 读者登录 → READER_PANEL
```

**登录页（PAGE_LOGIN）：**

- 三个 Tab：登录 / 注册 / 忘记密码
- 内嵌输入框（InlineInput）支持光标闪烁、密码遮掩
- Tab 键切换焦点、Enter 提交
- 登录自动区分管理员（账号密码匹配）和读者

**管理员面板（PAGE_ADMIN_PANEL）：**

- 侧栏按钮：新增 / 更改 / 删除 / 查找 / 显示所有 / 清空所有
- 弹窗对话框（模态，半透明遮罩）输入字段
- 右侧表格展示结果（分页，每页 8 条）

**读者面板（PAGE_READER_PANEL）：**

- 侧栏按钮：借阅 / 归还 / 查找 / 显示所有 / 个人信息 / 修改密码
- 归还时检查读者已借列表
- 个人信息显示账号、姓名、已借数量、借阅书目

**自绘控件：**

- `Button` — `RoundRect` + `DrawTextA` 居中
- `InlineInput` — 矩形框 + 键盘捕获 + 光标闪烁
- `InputField`（对话框内）— 同上，支持 Tab 切换焦点
- 表格 — 循环画线 + 文字，支持分页按钮

**对话框（模态）：**

- 半透明黑色遮罩 + 居中圆角矩形
- 多个输入字段，Tab 切换 / Enter 确认 / Escape 取消

**数据持久化时机：** 程序退出时自动保存所有链表到 `*.dat` 文件；启动时自动加载；若 `book.dat` 不存在则初始化 6 本示例图书。

---

## 常见 API 速查

### 图书 CRUD

```c
// 新增图书
add_book(&g_books, "文学", 101, "红楼梦", "曹雪芹", 59.0f, 10);

// 模糊查找（返回新链表，需要 free）
Book *result = find_book_by_name(g_books, "红");

// 精确查找
Book *b = find_book_by_name_exact(g_books, "红楼梦");
Book *b2 = find_book_by_num(g_books, 101);

// 修改
update_book(g_books, "红楼梦", "文学", 101, "红楼梦(新版)", "曹雪芹", 69.0f, 15);

// 删除（已借出时返回 -1）
int ret = delete_book(&g_books, "红楼梦", 101);

// 统计
int count = get_book_count(g_books);
```

### 读者操作

```c
// 注册（重复返回 -1）
register_reader(&g_readers, 2024001, "123456", "张三", "我的宠物名");

// 登录
Reader *r = reader_login(g_readers, 2024001, "123456");
if (r == (Reader*)-1) { /* 已锁定 */ }
else if (r) { /* 成功 */ }

// 借阅/归还
borrow_book(r, g_books, &g_lend_details, "红楼梦");
return_book(r, g_books, &g_lend_details, "红楼梦");

// 改密
change_password(r, "旧密码", "新密码");
change_mishi(r, "新密保");
```

### 文件操作

```c
// 读取
g_books = read_book_from_file("book.dat");

// 写入
write_book_to_file(g_books, "book.dat");

// 释放链表
free_book_list(&g_books);
```

### 管理员

```c
// 登录
Admin *a = admin_login(g_admins, 1001, 123456);

// 初始化默认管理员
init_default_admin(&g_admins);
```

---

## 当前上下文（最新状态）

- **完成阶段：** 全部代码已完成，可编译运行
- **GUI**：EasyX ANSI 版（`EasyXa.lib`），浅色简洁风，白色卡片布局
- **数据结构**：4 条单向链表（Book / Reader / Admin / LendDetail）
- **登录安全**：连续 3 次密码错误锁定 60 秒，支持密保找回
- **业务规则**：每人最多借 5 本，有借出记录的图书不可删除
- **分页**：表格每页 8 条，支持上一页/下一页
- **数据文件**：`book.dat` / `reader.dat` / `admin.dat` / `lenddetail.dat`（与 exe 同目录）
- **默认管理员**：账号 `1001`，密码 `123456`
- **示例图书**：红楼梦、C程序设计、三国演义、数据结构、西游记、算法导论（首次启动时初始化）
