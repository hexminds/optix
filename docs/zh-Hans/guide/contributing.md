---
title: 参与贡献
description: 如何为 optix 做贡献
---

# 参与贡献

感谢你愿意为 optix 做贡献！

## 开始之前

1. 在 GitHub 上 **Fork** 仓库
2. **Clone** 你的 fork：
   ```bash
   git clone https://github.com/YOUR_USERNAME/optix.git
   cd optix
   ```
3. **新建分支**：
   ```bash
   git checkout -b feature/my-feature
   ```

## 开发环境

### 前置条件

- C 编译器（GCC 9+ 或 Clang 10+）
- CMake 3.20+
- Ninja（推荐）
- clang-format
- clang-tidy

### 构建

```bash
cmake -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DOPTIX_BUILD_TESTS=ON \
  -DOPTIX_BUILD_EXAMPLES=ON

cmake --build build --parallel
```

### 运行测试

```bash
ctest --test-dir build --output-on-failure
```

### 格式化代码

```bash
./scripts/format.sh
```

### 运行静态分析

```bash
./scripts/lint.sh
```

## 提交改动

1. 从 `master` 切出主题分支
2. 按代码风格规范修改
3. 为新功能补充测试
4. 必要时更新文档
5. 跑完整测试套件
6. 用清晰的提交信息提交

## 提交信息

使用 [Conventional Commits](https://www.conventionalcommits.org/) 规范：

```
type(scope): description

feat(parser): add support for repeated options
fix(memory): prevent double-free on cleanup
docs(api): update argument examples
test(groups): add edge case tests
```

类型取值：`feat`、`fix`、`docs`、`style`、`refactor`、`test`、`chore`

## Pull Request

1. 确保全部测试通过
2. API 有变动时同步更新文档
3. 填写 PR 模板
4. 关联相关 issue
5. 保持 PR 聚焦

## 代码风格

要点：

- 遵循 C99 标准
- 4 空格缩进
- K&R 大括号风格
- C 代码用 `snake_case`，C++ 类用 `PascalCase`
- 所有公共 API 都要有 Doxygen 注释

## 有问题？

- 查看 [常见问题](https://hexminds.github.io/optix/zh-Hans/guide/faq)
- 搜索 [discussions](https://github.com/hexminds/optix/discussions)
- 发起新的 discussion

感谢你的贡献！
