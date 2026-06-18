# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 仓库性质

这是一个大学计算机科学课程资料仓库（shucs），包含课程笔记、实验报告、试卷、课件和源码。不是软件工程项目，没有构建系统或测试套件。

## 目录结构

每个顶级目录对应一门课程，通常包含以下子目录：
- 课程笔记 / 课程资料 — 课件、笔记
- 实验 — 实验报告和代码
- 试卷 — 历年考题
- 课本 — 教材资源
- 课程作业 — 平时作业

## 语言和技术栈

- C++（数据结构、面向对象、操作系统、编译原理）
- C（编译原理、C语言课程）
- Python（数据库、数据分析、科学进展、计算机组成原理）
- Java（数据库、JAVA程序设计）
- SQL（数据库）
- x86 Assembly（汇编语言）
- Verilog（计算机组成原理实验）

## 编辑规范

- 课程目录名使用中文，保持现有命名风格
- 每门课程有独立的 README.md，记录课程内容索引
- 根目录 README.md 是课程总目录，新增课程时需同步更新
- 笔记使用 Markdown 格式（Obsidian 编辑器）
- `.obsidian/` 目录是编辑器配置，不要修改

## Git 工作流

- 主分支：`main`
- `.gitignore` 已配置，排除 `.DS_Store` 等系统文件
- GitHub Actions 有 pylint 检查（`.github/workflows/pylint.yml`）
- 特别注意：当某个文件出现

```md
---
注意:
---
```

等类似警告事项时，不可git上传

## 工作原则

不可随意修改文件内容，
不可泄漏用户隐私信息比如姓名等，
如遇到泄漏，立刻请求用户是否需要删除或修改对应内容。

