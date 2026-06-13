# EasyX GUI 美化设计

## 概述

将图书管理系统从纯 Win32 GDI 迁移至 EasyX 图形库，浅色简洁风 UI 改造。

## 颜色方案

| 元素 | 颜色 |
|------|------|
| 窗口背景 | `#F0F2F5` |
| 卡片/侧栏 | `#FFFFFF` |
| 主色调（按钮、标题） | `#1976D2` |
| 主文字 | `#212121` |
| 次要文字 | `#757575` |
| 分割线 | `#E0E0E0` |
| 输入框边框（焦点） | `#1976D2` |
| 输入框背景 | `#F5F5F5` |
| 表格表头 | `#E3F2FD` |
| 表格行交替 | `#FFFFFF` / `#FAFAFA` |
| 成功/错误 | `#43A047` / `#E53935` |

## 页面布局

### 登录页
- 居中白色卡片（400×500），浅灰背景
- 顶部标题「图书管理系统」
- 扁平 Tab：登录 / 注册 / 忘记密码
- 输入框左对齐，占位文字位于框上方
- 蓝色「登录/注册」按钮

### 管理员/读者面板
- 顶部标题栏（白色，底部蓝线分割）
- 左侧白色侧栏（210px），6 个功能按钮
- 底部「返回登录」按钮
- 右侧白色卡片区显示表格或提示文字

### 对话框
- 居中白色卡片，深色半透明遮罩
- 标题 + 分割线
- 字段标签在上，输入框在下
- 确认 / 取消按钮

## 技术变更

- GUI 层从 Win32 GDI 迁移到 EasyX
  - `solidroundrect` 替代 `RoundRect`
  - `drawtext` 替代 `DrawTextA`
  - `settextstyle` 替代 `CreateFont`
  - `peekmessage` 替代 `GetMessage/DispatchMessage`
  - 窗口子类化处理 IME 中文输入（保留现有方案）
  - `BeginBatchDraw/FlushBatchDraw` 双缓冲
- 业务逻辑层（book_core.c）和头文件（book.h）不变
- 编译方式：`cl book_core.c book_gui.c EasyXw.lib winmm.lib`

## 不变内容

- 页面状态机（PAGE_LOGIN / PAGE_ADMIN_PANEL / PAGE_READER_PANEL）
- 所有业务逻辑函数调用
- 全局状态变量
- 输入框/对话框交互逻辑
- 分页、表格数据源
