# phoneME-iOS HD 文字清晰化（Canvas 超采样 N×）补丁包

作者改动基于 phd051199/phoneME-iOS @ main (0.3.10)，按安卓 J2ME-Loader-HD 的思路：
把 Canvas 后备缓冲放大 N 倍（默认 N=2），所有绘制坐标保持逻辑值、物理像素乘 N，
文字由 CoreText 按 N 倍字号重新光栅化，最后整帧缩小回屏幕。

## 包内文件

- `phoneME-canvas-supersample.patch` —— 统一 diff，改 6 个文件 + 新增 2 个
- 其余路径与仓库一一对应，是改好的完整文件（可直接上传覆盖）：
  - `Core/include/phoneme/graphics/CanvasScale.hpp`（新增，N 的默认值）
  - `Core/include/phoneme/graphics/Image.hpp`
  - `Core/src/graphics/Image.cpp`
  - `Core/src/graphics/Graphics.cpp`
  - `Core/src/graphics/TextRasterizer.cpp`
  - `Core/src/runtime/Runtime.cpp`
  - `Core/src/vm/GraphicsNatives.cpp`
  - `.github/workflows/build-ipa.yml`（新增，Actions 出 ipa）

## 上线步骤（全部在 GitHub 网页完成）

1. Fork https://github.com/phd051199/phoneME-iOS 到你的账号。
2. 把本包里的文件按相同路径上传到 fork：
   - 点 “Add file → Upload files”，把对应文件拖到对应目录（GitHub 会保留相对路径时可直接拖整个文件夹；逐个小文件上传也可）。
   - 也可以本地 `git apply phoneME-canvas-supersample.patch` 后 push。
3. 打开 fork 的 **Actions** 页签，允许 workflow，选择 `Build phoneME HD IPA` → **Run workflow**：
   - `canvas_scale=1`：对照组，等同原版（验证补丁没改坏东西）
   - `canvas_scale=2`：默认 HD
   - `canvas_scale=3`：更锐、更吃 CPU（发热/掉帧就回 2）
4. 等 15~25 分钟（首次），下载 Artifact `phoneME-hd-s2` 里的 `phoneME-hd-s2.ipa`。
5. 传到手机 → 分享给 TrollStore → Install。
6. 进游戏截图，和原版对比（同画面、同 FPS，看汉字笔画边缘）。

## 原理与改动点

- `Image` 增加 `pixel_scale`：画布图像按 物理尺寸 = 逻辑尺寸 × N 分配，
  `set_pixel/pixel` 仍收逻辑坐标，写入时展开成 N×N 设备像素块。
- `Graphics.cpp`：矩形填充/清除/图像 blit/drawRGB 按 N 缩放；线条、圆角、弧、三角
  通过 `Image::set_pixel` 自动成块（等价于安卓 canvas.scale(N,N) 的粗 N 倍描边）。
- `TextRasterizer.cpp`：N>1 时所有文本走 CoreText，pointSize=10pt×N，
  mask 高度 14×N、基线 2×N、padding×N；mask 和字体缓存键加入 scale 维度；
  advance/字宽仍是逻辑值（布局不变）。
- `Runtime.cpp`：Canvas 图像按 N 倍分配、framebuffer 按 N 倍 resize；
  `send_pointer` 把宿主设备坐标除以 N 变回逻辑坐标。
- 没有改 Swift、没有改 Info.plist（workflow 打包时补 `PhoneMETrollStoreJIT=true`）。

## 已知限制（这是 v1 最小版）

- 只对系统分配的 Canvas / GameCanvas 缓冲生效；游戏自己 `Image.createImage` 出来再
  画字的离屏图仍是 1×。大部分游戏直接画到 Canvas，所以首要痛点能解决。
- 游戏图片素材（Sprite/TiledLayer）是 1×，画到 N× 画布上按最近邻放大成块；
  文字清晰了，图片保持像素感（和安卓那套一致）。下一步可以做双线性放大素材。
- N 越大越吃 CPU（N=3 是 9 倍像素量）；iOS 上建议先试 2。
- 没有本机编译验证过：改动是人工按源码写的，首轮 CI 可能有 1~3 个编译错误要修。

## 疑似编译风险点（首轮报错时优先看）

- `Image::create_mutable_scaled` / `store_logical_pixel` 的声明与定义是否匹配
- `Graphics.cpp` 中 `blit_linear_pixels`/`blit_strided_pixels` 新增参数默认值
- `TextRasterizer.cpp` 中 `cached_font(font, 1)` 与 `cached_font(font, scale)` 的调用处
- 如果报 `std::atomic` 相关或类型转换 warning 被当错误，按日志调整
