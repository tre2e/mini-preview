![SVG Banners](https://svg-banners.vercel.app/api?type=origin&text1=mini%20preview%20🤠&text2=💖%20Open%20Source&width=800&height=400)

# Mini Preview - Windows 实时小窗预览

使用 Windows DWM 缩略图 API 实现的小窗预览工具，和任务栏缩略图、Win+Tab 预览使用同一套底层机制。

## 功能

- **实时预览**：通过 `DwmRegisterThumbnail` 获取任意窗口的实时画面
- **系统托盘**：最小化到托盘，右键菜单快捷操作
- **窗口选择器**：可视化列表 + 搜索过滤选择要预览的窗口
- **无边框模式**（默认）：接近画中画的悬浮小窗体验
- **点击穿透**：预览窗上的鼠标点击会转发到源窗口（可操控源窗口的按钮、播放器等）
- **透明度调节**：鼠标滚轮调整预览窗透明度
- **缩放**：Ctrl+滚轮缩放窗口大小
- **拖拽移动**：无边框模式下点击任意位置拖动
- **边缘缩放手柄**：无边框模式下靠近窗口边缘即可拖拽缩放
- **保持宽高比**：预览内容始终保持源窗口比例（letterbox）
- **位置记忆**：关闭时记住窗口位置、大小和偏好设置
- **自定义快捷键**：右键菜单 → "快捷键设置..." 可自定义所有快捷键，配置持久化到 INI 文件

## 快捷键

| 默认快捷键 | 功能 |
|-----------|------|
| `Ctrl + Shift + P` | 选择鼠标当前悬停的窗口作为预览源 |
| `Ctrl + Shift + T` | 切换置顶/非置顶 |
| `Ctrl + Shift + H` | 切换有边框/无边框 |
| `鼠标滚轮` | 调整预览透明度 |
| `Ctrl + 滚轮` | 缩放预览窗大小 |
| `右键` | 打开功能菜单 |

所有快捷键均可在 **右键 → 快捷键设置** 中自定义。修改后即时生效，自动保存到 `MiniPreview.ini`。

## 构建

### MinGW (MSYS2)

```bash
# 编译资源文件
windres res/resource.rc -o build/resource.o
# 编译主程序 + 链接资源
g++ -std=c++20 -O2 -mwindows -o build/MiniPreview.exe src/main.cpp build/resource.o \
    -ldwmapi -luser32 -lgdi32 -lshell32 -lcomctl32 -static
```

### Visual Studio

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

运行 `build\Release\MiniPreview.exe`。

## 目录结构

```
mini-preview/
├── res/
│   ├── app.ico        ← 应用图标（可替换为任意 .ico）
│   └── resource.rc    ← 资源编译脚本
├── src/main.cpp
├── CMakeLists.txt
└── README.md
```

## 使用说明

1. 启动后，窗口默认无边框、置顶，显示提示文字
2. **选窗口**：按 `Ctrl+Shift+P` 选择鼠标下面的窗口，或右键 → "选择窗口..." 从列表中选取
3. 预览窗会实时显示目标窗口的画面
4. **点击预览窗**即可操作源窗口（例如点视频的播放/暂停按钮）
5. 右键菜单切换置顶、边框模式
6. 关闭窗口后配置自动保存到 `MiniPreview.ini`
7. 替换 `res/app.ico` 即可更改程序图标

## 技术说明

- 核心 API：`DwmRegisterThumbnail` / `DwmUpdateThumbnailProperties`
- 系统级实时缩略图，不需要自己做屏幕抓帧循环
- 鼠标事件自动转发到源窗口（DWM 内置）
- 和任务栏预览、Alt+Tab/Win+Tab 缩略图使用完全相同的 DWM 机制

## 已知限制

- 只支持 DWM 组合桌面（Win 7+ 默认开启）
- DRM 受保护内容可能显示为黑屏
- 源窗口最小化时预览可能不可用
