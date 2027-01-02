[English](INSTALL.md)

# 在 HiBy R1 上安装 GabagoolOS

最简单的方法是用手机或电脑打开[安装页面](https://smallgapsstudio.com/gabagoolos/install/)（英文），通过 Wi-Fi 安装。不需要数据线。步骤见下文，页面上每一步都有图片。在电脑上用 Chrome 或 Edge 打开同一个页面，也可以用数据线安装。

适用于运行 HiBy 固件 1.6、2.0 和 2.1 的 R1。

## 开始之前

1. 把 R1 充电到至少 50%。
2. 备份你的存储卡。
3. 从 HiBy 帮助中心 (https://store.hiby.com/apps/help-center) 下载 R1 官方固件，并妥善保存。这是你恢复原厂固件的退路。

## 通过 Wi-Fi 安装

R1 里要有一张至少剩余 500 MB 空间的 microSD 卡。如果 R1 正连着电脑，请先拔下来。

1. 在 HiBy 播放器中打开 **Wireless**，开启 **Wi-Fi**。连接到和手机或电脑相同的 Wi-Fi。
2. 在 HiBy 播放器的设置中打开 **Import Music via Wi-Fi**。R1 会显示它的地址。让这个界面一直开着。
3. 在[安装页面](https://smallgapsstudio.com/gabagoolos/install/)输入这个地址，然后点击 **Install**。页面会把一个文件 `r1.upt` 发送到存储卡。
4. 回到 R1，打开 **System > Firmware update > Via SD-card**，点按 **OK**。Firmware update 上面的那一行会重置 HiBy 播放器，注意不要点错。
5. 不要动它，等它完成。R1 会重新启动，解压 GabagoolOS 并启动它。

这个方法用于首次安装。能正常启动的 GabagoolOS 绝不会被覆盖。如果已经装过，请看“以后更新”。

## 手动安装：只用一个文件

这和安装页面发送的是同一个文件。你需要一台电脑，存储卡要有 500 MB 剩余空间。

1. 从[最新版本](https://github.com/SmallGaps/gabagoolOS/releases/latest)下载 `r1.upt`，不要改名。
2. 把存储卡根目录里的其他 `.upt` 文件都移走。然后把 `r1.upt` 复制到根目录，不要放进文件夹。
3. 推出存储卡，拔下数据线，然后打开 R1。
4. 在 HiBy 播放器中进入 **System > Firmware update > Via SD card**。确认后不要动它，等 GabagoolOS 启动。
5. 如果之后 `r1.upt` 还在存储卡上，把它删除。

## 手动安装：使用 zip

适合已经装有 GabagoolOS 的存储卡，或者你想看看存储卡上会放进什么。

大约十分钟。你需要 R1、它的 USB 数据线、一台电脑，以及[最新版本](https://github.com/SmallGaps/gabagoolOS/releases/latest)中的两个文件：

- `GabagoolOS-<version>-HiBy-R1.zip`：播放器本体，放在你的存储卡上。
- `GabagoolOS-<version>-boot-menu.upt`：启动菜单。用 HiBy 自带的升级程序刷入一次即可。

### 1. 把 GabagoolOS 放到存储卡上

压缩包里有一个名为 `.rockbox` 的文件夹。它的名字以点开头，所以电脑会把它隐藏起来。大家最常漏掉的就是这一步。

1. 解压压缩包。你会看到 `START HERE.txt`，显示隐藏文件后还会看到 `.rockbox` 文件夹。
2. 显示隐藏文件：
   - **Mac**：在访达中按 Cmd + Shift + .（句号键）。
   - **Windows 11**：文件资源管理器 > 查看 > 显示 > 隐藏的项目。
   - **Windows 10**：文件资源管理器 > 查看 > 勾选“隐藏的项目”。
   - **Linux 和 Chromebook**：在“文件”应用中按 Ctrl + H。
3. 把 `.rockbox` 复制到**存储卡根目录**，不要放进其他文件夹。
   - **如果是更新而不是首次安装**，请合并，不要替换，这样你的设置和游戏存档都会保留。在 Mac 上，按住 **Option** 键把 `.rockbox` 拖到存储卡上，然后选择**合并**。在 Windows 上，选择**替换目标中的文件**（Windows 会合并文件夹）。
4. 先在电脑上推出存储卡，再拔下数据线。

如果 `.rockbox` 被放深了一层，较新的启动菜单会自己找到它，并把它移到存储卡根目录，不会删除任何东西。

### 2. 刷入启动菜单（只需一次）

1. 把存储卡根目录里的其他 `.upt` 文件都移走。
2. 把 `GabagoolOS-<version>-boot-menu.upt` 复制到存储卡根目录，并重命名为 **`r1.upt`**。HiBy 的升级程序只认这个名字。
3. 推出存储卡，拔下数据线，然后打开 R1。
4. 在 HiBy 播放器中进入 **System > Firmware update > Via SD card**（系统 > 固件升级 > 通过 SD 卡）。确认后不要动它，等它自己重启。
5. 完成后，从存储卡上删除 `r1.upt`。

完成。现在 R1 会启动进入 GabagoolOS。如果想启动 HiBy 播放器，请在 GabagoolOS 中进入**设置 > 系统 > 高级 > 启动菜单**，然后点按**重新启动进入双系统选择**。

无论用哪种方法安装，启动菜单都是 HiBy 自己的 2.1 固件，外加一个小菜单。如果你的 R1 原来是 1.6 或 2.0，它的 HiBy 播放器也会随之升到 2.1。这是正常的。

## 以后更新

连接 Wi-Fi，然后进入**设置 > 系统 > 软件更新 > 检查更新**。在 1.6.5 及更早版本中，它位于**设置 > 软件更新**。播放器会下载更新、校验，然后询问是否重启。你的设置、音乐、播放列表和存档都不会被改动。同一界面中的**上一个版本**可以让你退回。

## 从其他自制固件迁移

- 通过 Wi-Fi 或只用一个文件安装时，不需要做任何准备。如果存储卡上有原版 Rockbox 或基于它的固件的 `.rockbox` 文件夹，它会被改名为 `.rockbox-old-1`，并留在存储卡上。
- 使用 zip 时，请先自己给那个文件夹改名，例如改成 `.rockbox-old`，以免两者混在一起。
- 把文件放在自己文件夹里的固件可以保持原样。刷入我们的启动菜单后，会替换掉另一个固件的启动菜单。

如果想腾出空间，之后可以删除旧文件夹。

## 恢复原厂固件

1. 把 HiBy 官方固件文件以 `r1.upt` 为名复制到存储卡根目录（先移走其他 `.upt` 文件）。
2. 在 GabagoolOS 中进入**设置 > 系统 > 高级 > 启动菜单**，然后点按**重新启动进入双系统选择**。选择 **HiBy Player**，然后进入 **System > Firmware update > Via SD card**。
3. 这样就会移除启动菜单。如果想腾出空间，可以删除 `.rockbox` 文件夹。你的音乐不会被改动。

## 如果 R1 无法开机

如果安装启动菜单时电池没电或存储卡出了问题，就可能出现这种情况。安装程序写入的是 R1 自身的存储，而不是你的存储卡，所以音乐应该没事。

**先等一等。** 安装过程看起来就像开机很慢，通常需要一分钟左右。让 R1 插着存储卡充电 20 分钟，期间不要按任何键。然后照常开机，等待 5 分钟。

**还是没反应？** 按住电源键 15 秒关机。按住音量加键不放，再按电源键，然后继续按住音量加键 10 秒。等待 5 分钟。如果启动菜单文件还在存储卡上，就会重新安装启动菜单。

**如果还不行，** 就在存储卡上放一个新文件。R1 无法开机时，电脑不能通过它读取存储卡，所以你需要读卡器，或者带卡槽的电脑或手机。

1. 从[最新版本](https://github.com/SmallGaps/gabagoolOS/releases/latest)下载 `GabagoolOS-<version>-boot-menu.upt`。不是 zip，也不是 `.gbupdate` 文件。
2. 按住电源键 15 秒，关闭 R1。取出存储卡，放进读卡器。
3. 把文件复制到存储卡根目录，不要放进文件夹，并重命名为 `r1.upt`。如果已经有 `r1.upt`，就替换它。如果有 `update.upt`，把它移到某个文件夹里。
4. 在电脑上推出存储卡，再放回 R1。
5. 按住音量加键不放，再按电源键，然后继续按住音量加键 10 秒。
6. 5 分钟内不要动它。它会安装文件并自动开机。
7. 恢复正常后，从存储卡根目录删除 `r1.upt`。

**仍然无法开机？** 用 HiBy 官方固件重复第 2 到第 6 步。在 [HiBy 帮助中心](https://store.hiby.com/apps/help-center)打开 "HiBy R1 Firmware Download & Guidance"。请选择 **V2.1**，不要选更旧的版本。这样会恢复 HiBy 播放器，并移除我们的启动菜单。GabagoolOS 和你的音乐仍会留在存储卡上。HiBy 播放器打开后，先让 R1 开机一分钟，再关机。

音量减键在这里没有用。它打开的是我们的启动菜单，而缺少的正是这一部分。

我们试过用这种方法安装启动菜单文件，但只在一台仍能正常使用、出厂早于 HiBy 固件 2.0 的 R1 上试过。我们没有在无法开机的 R1 上试过，也没有试过 HiBy 的 V2.0 和 V2.1 文件。

还是解决不了？请写信到 hello@smallgapsstudio.com，告诉我们屏幕上显示什么。

## 遇到问题时

- **“GabagoolOS isn't on this card”**（存储卡上没有 GabagoolOS）：R1 在存储卡根目录找不到 `.rockbox`。把它复制过去（第 1 步，记得先显示隐藏文件）。
- **“GabagoolOS couldn't start”**（GabagoolOS 无法启动）：文件在，但已损坏，常常是因为复制没有完成。从压缩包里重新复制 `.rockbox`，并像第 1 步更新时那样合并。在 Mac 上不要选择**替换**，那会删除你的设置和游戏存档。没有出现**合并**按钮，或者仍然无法启动？先把存储卡上的 `.rockbox` 改名为 `rockbox-old`，再复制新的。GabagoolOS 会像全新安装一样启动，你原来的设置和存档仍保留在 `rockbox-old` 里。
- **一直停在启动画面**：存储卡上可能有文件损坏。按住电源键直到屏幕熄灭，取出存储卡，放进电脑上的读卡器。用 Chrome 或 Edge 打开[安装页面](https://smallgapsstudio.com/gabagoolos/install/)，选择存储卡，然后点按按钮。页面会检查每个文件，并替换损坏的文件。你的设置、主题、播放记录和播放列表都会保留。
- **“Cannot boot Rockbox!”**：和第一种情况相同，只是出现在较旧的启动菜单上。
- 在这些画面上按任意键即可进入启动菜单。HiBy Player 也在这个菜单里。
- **其他问题**：在 GabagoolOS 中进入**设置 > 系统 > 错误报告 > 生成错误报告**，然后把存储卡根目录下的 `gabagool-report-….txt` 文件通过 [GitHub issue](https://github.com/SmallGaps/gabagoolOS/issues) 或 [r/GabagoolOS](https://www.reddit.com/r/GabagoolOS/) 发给我们。

## 爱护你的存储卡（Look after your card）

- 拔下数据线之前，一定要先在电脑上推出存储卡。
- 在 GabagoolOS 中关机（按住电源键，然后关机），不要等电池耗尽。
- 如果 GabagoolOS 提示 **“你的 SD 卡需要快速检查”**，请在磁盘工具中运行“急救”（Mac），或使用 属性 > 工具 > 检查（Windows），然后把存储卡插回去。

GabagoolOS 是粉丝项目，并非由 HiBy 制作或提供支持。刷写固件风险自负；请把 HiBy 官方固件文件放在手边。
