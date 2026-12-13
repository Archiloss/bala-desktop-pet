# 复现吧啦，或者把它换成自己的猫

可以从三个地方起步。只编译程序用仓库附带的图集。想改动作，先导出整帧。要重新做一只猫，再准备参考照和分镜。所有命令都在独立的本地克隆中执行，默认使用 macOS 作为构建机。

<a id="build"></a>
## 1　用现有图集编译

安装 Xcode Command Line Tools。构建 Windows 版本还需 Python 3 和 PATH 中的 lld-link，或安装含 rust-lld 的 Rust 工具链。这里用 Clang 交叉编译 Windows x64，无需 Windows SDK。

```bash
git clone https://github.com/Archiloss/bala-desktop-pet.git
cd bala-desktop-pet
git switch -c my-cat v1.9.3
cd src
bash build-mac.sh
bash build-win.sh
python3 wincheck.py
```

可只运行所需平台的构建命令。输出在仓库根目录，分别是 `吧啦.app` 和 `Bala.exe`。Mac 构建会本地签名。Windows 检查会解析 PE、导入表、图标、菜单和内嵌图集。运行时不读用户照片，也不连接生成服务。

<a id="frames"></a>
## 2　先做一次小改动

以下各节均从 `src/` 执行。导出和重建需要 Python、图像库和 LZ4。参考环境为 Python 3.14.5、LZ4 1.10.0，Python 依赖见 [requirements.txt](../requirements.txt)。

```bash
brew install lz4
export BALA_LZ4="$(brew --prefix lz4)/lib/liblz4.dylib"
python3 -m venv ../.venv
source ../.venv/bin/activate
python3 -m pip install -r ../requirements.txt
python3 frames.py export ../private/plates
mkdir -p ../private/edit
cp ../private/plates/072.png ../private/edit/
```

打开 `private/edit/072.png`，它是正面看向中央的原始姿势。保留 480 × 480 画布、透明背景、眼睛中心和脚底线，保存为 RGBA PNG。修改文件名对应的画面即可，一次可以放多张。完全不改时，这个例子也是一次无损往返测试。

```bash
python3 frames.py build ../private/edit
# 没有改图时，两份散列应一致
shasum -a 256 atlas.bin ../private/remix/atlas.bin
```

确认后再执行以下命令替换工作副本。保留原文件以便回退。工具遇到已有的输出目录会停止，下一轮先将旧输出目录改名。

```bash
cp -n atlas.bin ../private/original.bin
cp ../private/remix/atlas.bin atlas.bin
cp ../private/remix/verify.raw ../verify.raw
clang -O2 test.c -o ../check && ../check
bash build-mac.sh
bash build-win.sh
```

可导出 000–1238。直接替换仅接受 000–374。375–1238 的画面复用基础姿势和摆尾区域，修改基础姿势会传递到组合画面，尾部矩形内的改动会被覆盖。要改摆尾请修改 depth.png 和 extra.py 并完整重建。要让正面中央表情在闭眼、眯眼和摆尾时也一致，同步处理 072、115、262、174–179、309–311。整帧替换不会修改生成素材表，下一次运行 `remake.sh` 会覆盖这种改法。准备长期维护时，应保留替换 PNG 和替换步骤，或直接修改素材表。

<a id="photos"></a>
## 3　从参考照片开始

### 选一只猫的固定外观

吧啦使用了多角度照片作为外观参考，两段视频辅助观察节奏。原始私人文件未发布。可复用的是生成后的素材表、关键提示、标定参数和处理代码。用新的照片重新生成时，模型和随机性都会影响结果，无法保证像素相同。

1. 选自然光下的正脸、左右三分之二脸、全身侧站、坐姿和完整尾巴。避免广角近脸、滤镜、遮爪和背光。把参考文件留在本地 `private/`，提交前核对 Git 暂存区。
2. 分两张参考板。一张放眼睛、鼻头、嘴边、额纹和耳尖，另一张放肩高、肩到臀长度、四足落点和尾长。为同一只猫写一行固定描述。吧啦的例子是浅金渐层、奶白下巴和胸口、粉鼻带深边、黑瞳孔外一圈低饱和绿色虹膜、较深的尾尖。换猫时删掉这些特征，按自己的照片改。
3. 先选定一张中性侧站和一张正面坐姿。比对头宽与肩宽、肩高与躯干长度、眼间距和尾巴粗细。以后每次生成同时提供选定母图和相关角度的原照。不要逐帧把上一次生成结果当唯一参考，误差会累积。
4. 先生成同机位的整猫动作表，逐格淘汰换脸、多脚、尾根断开、眼色漂移和脖子扭曲的结果。保留脚掌空间，禁止按每格外接框独立拉满。需要反向时只镜像整帧。如果猫左右斑纹明显不同，需另做另一侧素材并修改镜像逻辑。

### 可直接改写的生成模板

[原始动作提示](../src/prompts.json) 和 [追视提示](../src/poses.json) 是迭代记录，部分早期文字仍写琥珀眼。复制时把冲突的眼色描述全部换成参考照中的颜色。以下为整理后的示例，补足最后一轮步态和表情规则。

> 以附件一锁定这只猫的脸和虹膜，附件二锁定体型、四肢比例和尾尖。固定平视相机、焦距、柔和自然光和主体尺度。像摄像机拍到的连续全身照片。每格只有同一只猫，完整保留耳尖、胡须、尾尖和足底，格子之间留透明空隙，无文字、框线、地面或投影。保持肩背和颈椎连续，避免卡通化。动作按从左至右、从上至下排列。

- **正面追视**　3 × 3。上排看左上、上、右上，中排看左、中央、右，下排看左下、下、右下。身体和脚固定，头眼协调。再做一组偏转幅度更小的表。侧身另做九格，远眼可自然遮挡。
- **步态**　4 × 4，纯白底，朝右。一个完整步周期拆成 16 个不同瞬间，末格与首格相邻且不重复。先从视频标出四只爪的触地、承重、离地和前摆，再逐格描述。用桌面位移抵消承重爪的后移，检查接缝和反向，不能只看帧编号。
- **表情**　把前 30 个面部裁切按 expressions.py 中 ids 的顺序排成 5 列 6 行。分别生成半闭和闭眼两张同构表。保留两眼中心，闭眼线收在原眼角内。摆尾使用同机位尾姿，尾根要被臀部遮住。运行前离线合成完整帧，不在桌面实时拉动五官。
- **其他动作**　伸懒腰从站立到前爪伸出、胸口压低、眯眼，按逆序回站。进食、睡眠、逗猫棒、毛线球、起跳、转身分开生成。以现有表为构图模板，碗、球和逗猫棒等分离物件也要保留。

### 素材和定位

| 文件，位于 [src/v2](../src/v2) | 复现约束 |
| --- | --- |
| sleep、blink、meal、motion、play、ball、jump、bridge、stride | 1536 × 1024 RGBA。以原表格位为准，blink 在 timeline.py 中单独取样。 |
| gaze、soft、profile | 前两张 1254 × 1254，侧身 1536 × 1024。校准角度、眼高和脚底。 |
| pass、swing、cross、mid | 保留旧步态注册编号，最终行走帧由 long 覆盖。重跑完整脚本仍要提供。 |
| long | 1254 × 1254 RGB，白底 16 格。expressions.py 逐格去底、等比放置并定位眼睛。 |
| lids、drowsy、moods | 前两张 1145 × 1373，后者 1086 × 1448。重新记录眼睑中心和尾根位置。 |

[pack.py](../src/pack.py) 根据透明度和连通区域提取主体，多数九宫格要求恰好 9 个大于 20000 像素的主体。用相同的解剖参照标定比例，站立态脚底对齐 y=420。不要为了让趴下的猫和站立一样高而放大。换图时检查 timeline.py 的 shifts、pack.py 的 width 和定位、colour.h 的眼区，以及 expressions.py 的 pairs、halfPairs、裁切区域、步态瞳孔搜索范围和尾根重叠断言。绿色校色专为吧啦设置，其他眼色需同时改 finish.c 与 expressions.py。图标来自 blink 的首张画面。

| 新增素材 | 生成与排布 |
| --- | --- |
| scratch | 1254 × 1254，透明底 4 × 4。固定前爪与重心，让后爪抬起、轻挠耳后再落回。 |
| breath | 1086 × 1448，透明底两列四行。闭眼侧卧，腹部随呼吸微微起伏，保持下巴和脚掌接触地面。 |
| depth | 1536 × 1024，白底 4 × 4。低位尾尖从靠近镜头摆向远处，保持根部连接、毛色和粗细。 |

对持续姿势连续回放至少 20 秒。清醒时画面停留超过约 3.2 秒，检查是否漏了眨眼或微动作。对 480 像素画布中完整露出的尾巴，逐帧核对尾尖位移不超过 12 像素，尾部轮廓异或面积占并集低于 30%。单独观察出入画、换向、打断和脚底滑动。数值检查后还要看常速与慢放。

### 用给定素材重建

在干净分支、已激活上述虚拟环境并设置 BALA_LZ4 时执行。需要至少 4 GB 临时空间。该步骤会重新生成图集、图标、anim.h 和测试用原始像素。

```bash
bash remake.sh
shasum -a 256 atlas.bin
python3 colourtest.py
clang -O2 test.c -o ../check && ../check
```

本次 1.9.3 的 atlas.bin SHA-256 为 `bd0064d498841f9e008d7ec10bc0b6e62cb96608aa1c576b8317961353134b6f`。不同库版本可能影响压缩字节或取样。timeline.py 注册基础帧，finish.c 准备底图，expressions.py 加入步态、慢眨和摆尾组合，fringe.c 清理步态轮廓。extra.py 追加挠颈、呼吸和摆尾。像素采用预乘透明度 BGRA。664 个小端 32 位偏移对应 375 个完整画面块和 288 个共享尾部块，均用 LZ4 压缩。解码时将 140 × 95 的尾部块放回 (80,315)。未改图集时可跳过所有生成依赖。

<a id="test"></a>
## 4　动作、调试和验收

| 编号 | 含义 |
| --- | --- |
| 0–67 | 基础动作和桥接姿势，包含保留编号 |
| 68–85、102–110 | 正面强弱追视、侧身追视 |
| 86–101 | 散步和追逐共用的 16 帧步态 |
| 111–149、258–296 | 39 种姿势的闭眼和半闭眼 |
| 150–257、297–350 | 18 个正面角度搭配三种尾姿及不同眼睑状态 |
| 351–366、367–374 | 挠颈、睡眠呼吸 |
| 375–1238 | 3 种眼睑 × 18 个视角 × 16 种尾姿 |

在 [pet.c](../src/pet.c) 中，tick 根据时间、指针和窗口状态选动作。oldIndex 是动作姿势，plate 是带表情的实际画面。改眨眼看 expression 和 stroke，改侧身追踪看 watchSide，改动作切换看 [transitions.h](../src/transitions.h)，改菜单看 quick.h。重新命名发行时同步更改 Info.plist 的包名及标识符、win.c 的互斥名和窗口类，避免与原版互斥。

完成上一节重建后，在 src 运行下列检查。运行演示生成脚本还需支持 libx264 的 FFmpeg，输出会覆盖 media 内演示。

```bash
set -e
for name in test emotetest clicktest hovertest steptest flighttest chasecheck routes expandtest keytest; do
  clang -O2 "$name.c" -o ../check
  ../check
done
bash demo.sh
```

离线测试覆盖解码、镜像、点击、拖动、菜单、追视与动作中断。再在目标机器上检查浅色和深色桌面、三档大小、窗口关闭、快速反向以及慢放首尾接缝。足底在桌面的实际位置比帧号更有用。使用自己生成的猫替换后，旧测试中的轮廓命中坐标和相位断言也要按新图复核。

发布前检查 [代码许可](../LICENSE) 与 [素材署名要求](../ASSETS.md)。仅替换少数姿势时，程序依然含有原猫素材。
