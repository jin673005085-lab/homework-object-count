# 作业-数量识别

使用 C++、OpenCV 和 CMake 统计图片中的物品数量，分别展示连通域法和外轮廓法的结果。

## 实验结果

两张示例图均使用默认最小面积 `100`。人工计数用于对照，表中的算法列为程序实际输出。

| 示例图片 | 前景参数 | 人工计数 | 连通域法 | 外轮廓法 |
| --- | --- | ---: | ---: | ---: |
| [111.png](111.png)（回形针） | `dark` | 13 | 14 | 14 |
| [222.png](222.png)（硬币） | `light` | 10 | 10 | 10 |

`111.png` 左侧有一条深色边缘。阈值分割后，它被两种方法各计为一个目标，因此都比人工计数多 1。`222.png` 的两种计数均与人工计数一致。

| 示例 | 二值图 | 连通域（绿框） | 外轮廓（红线） |
| --- | --- | --- | --- |
| 111.png | ![回形针二值图](results/111-dark-binary.png) | ![回形针连通域标注](results/111-dark-components.png) | ![回形针外轮廓标注](results/111-dark-contours.png) |
| 222.png | ![硬币二值图](results/222-light-binary.png) | ![硬币连通域标注](results/222-light-components.png) | ![硬币外轮廓标注](results/222-light-contours.png) |

### 回形针的面积过滤

灰度图经 Otsu 阈值分割和开运算后，回形针与左侧黑边都成为白色前景。连通域法用 `CC_STAT_AREA` 统计每个连通区域的前景像素数。外轮廓法用 `contourArea` 计算外轮廓包围的面积，因此回形针内部的空隙也可能计入。两种方法都在计数和绘制标注前，跳过面积小于最小值的候选区域。

| `111.png` 中的区域 | 连通域面积（像素数） | 外轮廓面积（平方像素） |
| --- | ---: | ---: |
| 左侧黑边 | 3,355 | 2,550 |
| 13 枚回形针的面积范围 | 6,513–7,557 | 10,710.5–11,342.5 |

黑边虽然贯穿图像左侧，但很窄，两种算法量得的面积都小于任意一枚回形针。将最小面积设为 `5000`，即可排除黑边并保留全部回形针。

```powershell
.\build\object_count.exe ".\111.png" dark 5000
```

| 最小面积 | 连通域法 | 外轮廓法 | 人工计数 |
| ---: | ---: | ---: | ---: |
| 100（默认） | 14 | 14 | 13 |
| 5000 | **13** | **13** | 13 |

| 过滤后连通域（绿框） | 过滤后外轮廓（红线） |
| --- | --- |
| ![面积过滤后的回形针连通域](results/111-dark-min5000-components.png) | ![面积过滤后的回形针外轮廓](results/111-dark-min5000-contours.png) |

`5000` 是按这张图的实测面积选出的值。换图或缩放后，需要按目标大小调整最小面积。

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
