# Installing GabagoolOS on the HiBy R1

The easiest way is the [install page](https://smallgapsstudio.com/gabagoolos/install/): plug in the R1, choose its card and
press Install, in Chrome or Edge on a computer. This guide is for doing it by
hand.

About ten minutes. You need the R1, its USB cable, a computer and the two files
from the [latest release](https://github.com/SmallGaps/gabagoolOS/releases/latest):

- `GabagoolOS-<version>-HiBy-R1.zip`: the player. It lives on your SD card.
- `GabagoolOS-<version>-boot-menu.upt`: the boot menu. You flash it once with
  HiBy's own updater.

It works on R1s running HiBy firmware 1.6 and 2.0, including the newer units
that ship with 2.0.

## Before you start

1. Charge the R1 to at least 50%.
2. Back up your SD card.
3. Download HiBy's official R1 firmware from HiBy's help centre
   (https://store.hiby.com/apps/help-center) and keep it somewhere safe. It's
   your way back to stock.

## 1. Put GabagoolOS on the card

The zip holds a folder called `.rockbox`. Its name starts with a dot, so your
computer hides it. That's the part people miss most.

1. Unzip the zip. You'll see `START HERE.txt` and, once hidden files show,
   the `.rockbox` folder.
2. Make hidden files show:
   - **Mac:** in Finder, press Cmd + Shift + . (the period key).
   - **Windows 11:** File Explorer > View > Show > Hidden items.
   - **Windows 10:** File Explorer > View > tick Hidden items.
   - **Linux and Chromebook:** press Ctrl + H in the Files app.
3. Copy `.rockbox` to the **top of the card**, not inside another folder.
   - **Updating, not a first install?** Merge, don't replace, so your settings
     and saves stay. On a Mac, hold **Option** while you drag `.rockbox` onto
     the card and choose **Merge**. On Windows, choose **Replace the files in
     the destination** (Windows merges folders).
4. Eject the card on your computer before you unplug the cable.

If `.rockbox` ended up one folder too deep, newer boot menus find it and move
it to the top of the card by themselves. Nothing is deleted.

## 2. Flash the boot menu (once)

1. Move any other `.upt` file off the top of the card.
2. Copy `GabagoolOS-<version>-boot-menu.upt` to the top of the card and rename
   it **`r1.upt`**. HiBy's updater looks only for that name.
3. Eject the card, unplug the cable and turn the R1 on.
4. In the HiBy player: **System > Firmware update > Via SD card**. Confirm, and
   leave it alone until it restarts.
5. Delete `r1.upt` from the card afterwards.

The boot menu is HiBy's own firmware 2.0 with a small menu added. If your R1 was
on 1.6, this moves its HiBy player to 2.0 as well. That's expected. If your R1
is on 2.1, this moves it back to 2.0. If 2.1 fixed your screen, Wi-Fi or
Bluetooth, wait for our 2.1 version.

Done. The R1 now starts in GabagoolOS. To start the HiBy player instead, open
**Settings > System > Advanced > Start menu** in GabagoolOS and tap **Restart to
dual boot**.

## Updating later

Join Wi-Fi, then **Settings > System > Software update > Check for updates**. On
1.6.5 and older it's **Settings > Software update**. The player downloads the
update, checks it and asks to restart. Your settings, music, playlists and saves
are never touched. **Previous version** on the same screen takes you back.

## Coming from another custom firmware

1. If the card already has a `.rockbox` folder from that firmware (plain
   Rockbox and firmwares built on it use one), rename it first, for example to
   `.rockbox-old`, so the two don't mix. Firmwares that keep their files in
   their own folders can stay as they are.
2. Then do steps 1 and 2 above. Flashing our boot menu replaces the other
   firmware's.

You can delete the old folders later if you want the space back.

## Going back to stock

1. Copy HiBy's official firmware file to the top of the card as `r1.upt`
   (move any other `.upt` off first).
2. In GabagoolOS, open **Settings > System > Advanced > Start menu** and tap
   **Restart to dual boot**. Choose **HiBy Player**, then **System > Firmware
   update > Via SD card**.
3. That removes the boot menu. Delete the `.rockbox` folder if you want the
   space back. Your music is never touched.

## If your R1 won't start

This can happen if the battery or the card gave out while the boot menu was
being installed. The installer writes to the R1's own memory, not to your card,
so your music should be fine.

**First, give it time.** An install looks like a slow start and normally takes
about a minute. Leave the R1 on a charger for 20 minutes with the card in, and
don't press anything. Then turn it on as usual and wait 5 minutes.

**Still nothing?** Hold Power for 15 seconds to turn it off. Hold Volume Up,
press Power, and keep holding Volume Up for 10 seconds. Wait 5 minutes. If the
boot menu file is still on your card, this installs it again.

**If that doesn't help,** put a fresh file on the card. The R1 can't show its
card to a computer while it won't start, so you need a card reader, or a
computer or phone with a slot for the card.

1. Download `GabagoolOS-<version>-boot-menu.upt` from the [latest
   release](https://github.com/SmallGaps/gabagoolOS/releases/latest). Not the
   zip, and not the `.gbupdate` file.
2. Hold Power for 15 seconds to turn the R1 off. Take the card out and put it
   in the reader.
3. Copy the file to the top of the card, not inside a folder, and rename it
   `r1.upt`. If there is already an `r1.upt`, replace it. If there is an
   `update.upt`, move it into a folder.
4. Eject the card and put it back in the R1.
5. Hold Volume Up, press Power, and keep holding Volume Up for 10 seconds.
6. Leave it alone for 5 minutes. It installs the file and starts by itself.
7. When it's back, delete `r1.upt` from the top of the card.

**Still not starting?** Do steps 2 to 6 again with HiBy's own firmware. On
[HiBy's help centre](https://store.hiby.com/apps/help-center), open "HiBy R1
Firmware Download & Guidance". If your R1 had HiBy 2.1 before you installed our
boot menu, choose **V2.1**. Otherwise choose **V2.0**, not an older one. That
brings back the HiBy player and removes our boot menu. GabagoolOS and your music
stay on the card. When the HiBy player opens, leave the R1 on for a minute
before you turn it off.

Volume Down doesn't help here. It opens our boot menu, and that is the part
that's missing.

We've tried installing the boot menu file this way, but only on an R1 that still
worked, from before HiBy firmware 2.0. We haven't tried it on one that won't
start, and we haven't tried HiBy's V2.0 or V2.1 file.

Stuck? Write to hello@smallgapsstudio.com and say what the screen shows.

## If something goes wrong

- **"GabagoolOS isn't on this card"**: the R1 can't find `.rockbox` at the top
  of the card. Copy it there (step 1, with hidden files showing).
- **"GabagoolOS couldn't start"**: the files are there but broken, often from
  a copy that didn't finish. Copy `.rockbox` from the zip again and merge, as
  for an update in step 1. On a Mac, don't choose **Replace**: it deletes your
  settings and saves. No **Merge** button, or it still won't start? Rename the
  `.rockbox` on the card to `rockbox-old`, then copy the fresh one. GabagoolOS
  starts as new, and your old settings and saves stay in `rockbox-old`.
- **It stays on the start picture**: a file on the card may be damaged. Hold
  Power until the screen goes dark, take the card out and put it in a card
  reader on your computer. Open the [install
  page](https://smallgapsstudio.com/gabagoolos/install/) in Chrome or Edge,
  choose the card and press the button. It checks every file and replaces the
  bad ones. Your settings, themes, history and playlists stay.
- **"Cannot boot Rockbox!"**: the same as the first one, on an older boot menu.
- Press any button on those screens to get the boot menu. HiBy Player is in that
  menu too.
- **Anything else:** in GabagoolOS, **Settings > System > Bug reports > Make a
  bug report**, then send us the `gabagool-report-….txt` file from the top of the
  card in a [GitHub issue](https://github.com/SmallGaps/gabagoolOS/issues) or on
  [r/GabagoolOS](https://www.reddit.com/r/GabagoolOS/).

## Look after your card

- Always eject on your computer before you unplug the cable.
- Turn the R1 off from GabagoolOS (hold Power, choose Power off) rather than
  letting the battery run flat.
- If GabagoolOS says **"Your SD card needs a quick check"**, run First Aid in
  Disk Utility (Mac) or Properties > Tools > Check (Windows), then put the card
  back.

GabagoolOS is a fan project, not made or supported by HiBy. Flashing firmware
is at your own risk; keep HiBy's official file to hand.
