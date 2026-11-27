# 作业-数量识别

使用 C++、OpenCV 和 CMake 统计图片中的物品数量，分别展示连通域法和外轮廓法的结果。

## 运行环境

- 支持 C++17 的编译器和 CMake 3.15 或更高版本。
- 已安装并编译好的 OpenCV，且编译器和 OpenCV 的架构、工具链一致。

## 编译

在项目目录打开 PowerShell：

```powershell
cmake -S . -B build
cmake --build build --config Release
```

如果提示找不到 OpenCV，指定包含 `OpenCVConfig.cmake` 的目录后再编译：

```powershell
cmake -S . -B build -DOpenCV_DIR="D:/opencv/build"
cmake --build build --config Release
```

实际路径取决于 OpenCV 的安装方式。运行时需确保对应的 OpenCV DLL 在 Windows 的 PATH 中。不同 CMake 生成器输出的位置不同：Ninja 通常为 `build\object_count.exe`，Visual Studio 通常为 `build\Release\object_count.exe`。

## 使用方法

在项目目录下，将下面的路径换成自己的图片路径。支持包含中文的 Windows 路径，路径中有空格时请保留双引号。

```powershell
.\build\object_count.exe "D:\图片\物品.png" dark 100
```

如果使用 Visual Studio 生成器，将上面的程序路径换成 `.\build\Release\object_count.exe`。图片路径是必填参数，其余两个参数可以省略：

- `dark`：深色物品、浅色背景，默认值。
- `light`：浅色物品、深色背景。
- `100`：最小面积，默认值为 100，用于过滤较小噪点。

例如，对项目中的图片进行统计：

```powershell
.\build\object_count.exe ".\222.png" light
```

终端分别输出 `Connected components`（连通域数量）和 `External contours`（外轮廓数量）。程序同时展示二值图、连通域绿框和外轮廓红线；在窗口中按任意键退出。检查二值图时，物品应显示为白色。

## 实现原理和适用范围

程序依次进行灰度化、高斯模糊、Otsu 阈值分割和形态学开运算。连通域法通过 `connectedComponentsWithStats` 排除背景并按像素面积过滤；外轮廓法通过 `findContours` 的 `RETR_EXTERNAL` 查找外轮廓，并按轮廓面积过滤。两种面积的计算方式不同，结果可能不完全一致。

物品需与背景有明显亮度差异且彼此分离。接触或重叠的物品可能被计作一个；复杂背景或光照不均也可能导致误计数。可调整颜色参数和最小面积；粘连物品需要进一步采用分水岭等方法分离。
