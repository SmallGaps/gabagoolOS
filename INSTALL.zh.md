[English](INSTALL.md)

# 在 HiBy R1 上安装 GabagoolOS

大约十分钟。你需要 R1、它的 USB 数据线、一台电脑，以及[最新版本](https://github.com/SmallGaps/gabagoolOS/releases/latest)中的两个文件：

- `GabagoolOS-<version>-HiBy-R1.zip`：播放器本体，放在你的存储卡上。
- `GabagoolOS-<version>-boot-menu.upt`：启动菜单。用 HiBy 自带的升级程序刷入一次即可。

适用于运行 HiBy 固件 1.6 和 2.0 的 R1，包括出厂即为 2.0 的新机。

## 开始之前

1. 把 R1 充电到至少 50%。
2. 备份你的存储卡。
3. 从 HiBy 帮助中心 (https://store.hiby.com/apps/help-center) 下载 R1 官方固件，并妥善保存。这是你恢复原厂固件的退路。

## 1. 把 GabagoolOS 放到存储卡上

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

## 2. 刷入启动菜单（只需一次）

1. 把存储卡根目录里的其他 `.upt` 文件都移走。
2. 把 `GabagoolOS-<version>-boot-menu.upt` 复制到存储卡根目录，并重命名为 **`r1.upt`**。HiBy 的升级程序只认这个名字。
3. 推出存储卡，拔下数据线，然后打开 R1。
4. 在 HiBy 播放器中进入 **System > Firmware update > Via SD card**（系统 > 固件升级 > 通过 SD 卡）。确认后不要动它，等它自己重启。
5. 完成后，从存储卡上删除 `r1.upt`。

启动菜单就是 HiBy 自己的 2.0 固件，外加一个小菜单。如果你的 R1 原来是 1.6，它的 HiBy 播放器也会随之升到 2.0。这是正常的。

完成。现在 R1 会启动进入 GabagoolOS。如果想启动 HiBy 播放器，请**开机时按住音量减键**。

## 以后更新

连接 Wi-Fi，然后进入**设置 > 软件更新 > 检查更新**。播放器会下载更新、校验，然后询问是否重启。你的设置、音乐、播放列表和存档都不会被改动。同一界面中的**上一个版本**可以让你退回。

## 从其他自制固件迁移

1. 如果存储卡上已经有那个固件的 `.rockbox` 文件夹（原版 Rockbox 和基于它的固件都会用到），请先给它改名，例如改成 `.rockbox-old`，以免两者混在一起。把文件放在自己文件夹里的固件可以保持原样。
2. 然后按上面的第 1 步和第 2 步操作。刷入我们的启动菜单后，会替换掉另一个固件的启动菜单。

如果想腾出空间，之后可以删除旧文件夹。

## 恢复原厂固件

1. 把 HiBy 官方固件文件以 `r1.upt` 为名复制到存储卡根目录（先移走其他 `.upt` 文件）。
2. 按住音量减键开机，选择 **HiBy Player**，然后进入 **System > Firmware update > Via SD card**。
3. 这样就会移除启动菜单。如果想腾出空间，可以删除 `.rockbox` 文件夹。你的音乐不会被改动。

## 遇到问题时

- **“GabagoolOS isn't on this card”**（存储卡上没有 GabagoolOS）：R1 在存储卡根目录找不到 `.rockbox`。把它复制过去（第 1 步，记得先显示隐藏文件）。
- **“GabagoolOS couldn't start”**（GabagoolOS 无法启动）：文件在，但已损坏，常常是因为复制没有完成。从压缩包里重新复制一份 `.rockbox`，替换旧的，然后重新开机。
- **“Cannot boot Rockbox!”**：和第一种情况相同，只是出现在较旧的启动菜单上。
- 在这些画面上按任意键即可进入启动菜单。从那里总能打开 HiBy Player。
- **其他问题**：在 GabagoolOS 中进入**设置 > 系统 > 错误报告 > 生成错误报告**，然后把存储卡根目录下的 `gabagool-report-….txt` 文件通过 [GitHub issue](https://github.com/SmallGaps/gabagoolOS/issues) 或 [r/GabagoolOS](https://www.reddit.com/r/GabagoolOS/) 发给我们。

## 爱护你的存储卡（Look after your card）

- 拔下数据线之前，一定要先在电脑上推出存储卡。
- 在 GabagoolOS 中关机（按住电源键，然后关机），不要等电池耗尽。
- 如果 GabagoolOS 提示 **“你的 SD 卡需要快速检查”**，请在磁盘工具中运行“急救”（Mac），或使用 属性 > 工具 > 检查（Windows），然后把存储卡插回去。

GabagoolOS 是粉丝项目，并非由 HiBy 制作或提供支持。刷写固件风险自负；请把 HiBy 官方固件文件放在手边。
