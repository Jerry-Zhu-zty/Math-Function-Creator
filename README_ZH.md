# Math Function Creator

[English](README.md)

> 数学函数可视化软件⭐

##  功能

- [x] 绘制基本数学函数
- [x] 绘制隐函数
- [x] 通过变量改变步长实现动画
- [x] 内置脚本执行引擎[miniscript](https://github.com/Jerry-Zhu-zty/Mini-script)，可定制函数动画
- [x] 可在 RichEdit 窗格编辑并运行脚本；脚本、数学表达式、变量、动画设置和绘图属性统一保存在 JSON 文档中
  
## 效果展示

![implicit](./screenshot/implicit3.png)
![example](./screenshot/example.png)
![implicit](./screenshot/implicit2.png)
![help](./screenshot/help.png)

---

##  项目结构

```text
MFCApplication17/
  ├── ChildFrm.cpp / .h           # 子窗口框架
  ├── MainFrm.cpp / .h            # 主窗口框架
  ├── MFCApplication17.cpp        # 应用入口
  ├── MFCApplication17Doc.cpp     # 文档类
  ├── MFCApplication17View.cpp    # 视图类
  ├── Script.cpp / .h             # 脚本引擎实现
  ├── Coordinate.cpp / .h         # 坐标/绘图相关逻辑
  ├── MathExpression.cpp / .h     # 数学表达式处理
  ├── Variable.cpp / .h           # 变量管理
  ├── Resource files              # 图标、菜单、对话框资源
  └── res/                        # 资源文件目录
```

---
## 如何运行
- Windows中点击.exe文件即可运行程序。
##  如何编译

### 环境要求

- Windows 7 或更高版本
- Visual Studio 2019 或更高版本
- 已安装 C++ 桌面开发工作负载
- 已安装 C++ MFC for x64/x86组件
- 编译器包含路径中可用 `nlohmann/json.hpp`

### 编译步骤

1. 打开解决方案文件：
   - MFCApplication17.sln
2. 选择合适的配置（例如 Debug / x64）
3. 生成解决方案
4. 运行生成出的可执行文件
---

## 许可证
GPL-2.0 并附带针对 Microsoft Foundation Classes（MFC）库的链接例外
