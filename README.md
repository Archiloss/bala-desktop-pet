<div align="center">

# 吧啦 · Bala

一只会追着光标跑、趴在窗口上打盹的写实桌面猫。

<a href="https://github.com/Archiloss/bala-desktop-pet/blob/main/media/bala.mp4"><img src="media/bala.gif" width="640" alt="吧啦看向红点，被摸后慢慢眨眼，再伸懒腰、散步"></a>

**[▶ 看 21 秒完整演示](media/bala.mp4)** · [直接打开 MP4](https://raw.githubusercontent.com/Archiloss/bala-desktop-pet/main/media/bala.mp4) · [用自己的猫来做](docs/REMAKE.md)

[下载 macOS 版](https://github.com/Archiloss/bala-desktop-pet/releases/download/v1.9.3/Bala-1.9.3-macOS-universal.zip)　·　[下载 Windows 版](https://github.com/Archiloss/bala-desktop-pet/releases/download/v1.9.3/Bala-1.9.3-Windows-x64.exe)

</div>

演示由 1.9.3 的动作核心与正式图集离线回放。红点代表鼠标，镜头跟随吧啦，实际桌面背景透明。完整视频还展示了玩球、吃饭和准备入睡。

## 第一次见面

| 系统 | 打开方式 |
| --- | --- |
| macOS 12+，Apple 芯片或 Intel | 下载 ZIP，解压，将 **吧啦.app** 拖入「应用程序」后打开。看菜单栏的猫爪，Dock 里没有图标。 |
| Windows 10 / 11，x64 | 下载 **Bala-1.9.3-Windows-x64.exe**，保存到固定目录后双击。托盘里可找到控制入口。 |

两端都能离线运行，无需 Python、模型或账号。已有旧版时先退出旧版。请从 [Releases](https://github.com/Archiloss/bala-desktop-pet/releases/tag/v1.9.3) 下载对应文件，页面自动附带的 Source code 是源码。

**首次打开遇到安全提示**　Mac 版仅本地签名，未做 Apple 公证。Windows 版未做代码签名。先核对 [SHA-256](https://github.com/Archiloss/bala-desktop-pet/releases/download/v1.9.3/SHA256SUMS.txt) 和来源。确认信任后，Mac 可在尝试打开后到「系统设置 → 隐私与安全性」查看是否允许单独打开，Windows 可查看 SmartScreen 的「更多信息」。如系统策略禁止，保留系统保护，可选择[自行构建](docs/REMAKE.md#build)。校验命令在下载目录运行。

```sh
# macOS
shasum -a 256 Bala-1.9.3-macOS-universal.zip
```
```powershell
# Windows PowerShell
Get-FileHash .\Bala-1.9.3-Windows-x64.exe -Algorithm SHA256
```

## 试试这几个动作

- **停在眼前**　把鼠标从头顶移到脚边。正面和侧身都有方向追视，停一会儿还能看到慢眨眼和摆尾。
- **单击摸摸，双击逗猫**　按住可以拖动。追逐中单击会保留追逐状态。
- **右键 → 更多**　在同一个面板里选吃饭、睡觉、玩毛线球、散步或追鼠标。再次点「更多」收起，Esc 关闭。
- **跳上窗口**　先打开一个露出上边缘的普通窗口。空间足够时，吧啦可以跳上去、跟着窗口移动。也可选「回到桌面」。
- **退出**　从「更多」、菜单栏或托盘选择「退出吧啦」。

## 从照片到桌面

以同一只猫的多角度照片校准脸型、绿色虹膜、毛色与身形，用生成的姿势表组合成 **1,239 张 480 × 480 的完整画面**。运行时由 C 核心按动作和指针方向选帧，左右朝向整帧镜像。1.9.3 增加了间歇挠颈、睡眠呼吸和低位摆尾。横向追逐、侧站与正面姿势之间，头部大小和尾长仍有可见差异。快速转身和低帧率下仍可能看出帧间差异。

| 你想做什么 | 从这里开始 |
| --- | --- |
| 只编译现成的猫 | [双端构建](docs/REMAKE.md#build) |
| 改一张表情或导出透明 PNG | [整帧二创工具](docs/REMAKE.md#frames) |
| 换成自己的猫 | [参考照、生成提示、分镜与校准](docs/REMAKE.md#photos) |
| 调整互动或重录演示 | [动作逻辑与验证](docs/REMAKE.md#test) |

[MIT 代码许可](LICENSE) · [CC BY-NC 4.0 猫素材及演示](ASSETS.md)。使用吧啦素材二创请署名、标注改动并限非商业用途。原始私人照片和视频未上传。
