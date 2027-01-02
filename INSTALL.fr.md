[English](INSTALL.md)

# Installer GabagoolOS sur le HiBy R1

Le plus simple est de passer par le Wi-Fi, depuis la [page
d'installation](https://smallgapsstudio.com/gabagoolos/install/) (en anglais)
sur votre téléphone ou votre ordinateur. Pas besoin de câble. Les étapes sont
ci-dessous, et la page montre une image pour chacune. La même page peut aussi
installer avec le câble, avec Chrome ou Edge sur un ordinateur.

Il fonctionne sur les R1 sous firmware HiBy 1.6, 2.0 et 2.1.

## Avant de commencer

1. Chargez le R1 à 50 % au moins.
2. Sauvegardez votre carte SD.
3. Téléchargez le firmware officiel du R1 depuis le centre d'aide de HiBy
   (https://store.hiby.com/apps/help-center) et gardez-le en lieu sûr. C'est
   votre moyen de revenir au firmware d'origine.

## Par Wi-Fi

Il faut une carte microSD dans le R1, avec 500 Mo libres. Si le R1 est branché à
un ordinateur, débranchez-le d'abord.

1. Dans le lecteur HiBy, ouvrez **Wireless** et activez **Wi-Fi**.
   Connectez-vous au même Wi-Fi que votre téléphone ou votre ordinateur.
2. Dans les réglages du lecteur HiBy, ouvrez **Import Music via Wi-Fi**. Le R1
   affiche son adresse. Laissez cet écran ouvert.
3. Sur la [page
   d'installation](https://smallgapsstudio.com/gabagoolos/install/), tapez cette
   adresse et appuyez sur **Install**. La page envoie un seul fichier, `r1.upt`,
   sur la carte.
4. De retour sur le R1, ouvrez **System > Firmware update > Via SD-card** et
   touchez **OK**. La ligne au-dessus de Firmware update réinitialise le lecteur
   HiBy, alors regardez bien celle que vous touchez.
5. N'y touchez plus jusqu'à la fin. Le R1 redémarre, décompresse GabagoolOS et
   le lance.

C'est pour une première installation. Un GabagoolOS qui démarre n'est jamais
écrasé. Si vous l'avez déjà, voyez « Mettre à jour plus tard ».

## À la main, avec un seul fichier

C'est le même fichier que celui envoyé par la page d'installation. Il vous faut
un ordinateur et 500 Mo libres sur la carte.

1. Téléchargez `r1.upt` depuis la [dernière
   version](https://github.com/SmallGaps/gabagoolOS/releases/latest) et gardez
   son nom.
2. Retirez tout autre fichier `.upt` de la racine de la carte. Copiez ensuite
   `r1.upt` à la racine, pas dans un dossier.
3. Éjectez la carte, débranchez le câble et allumez le R1.
4. Dans le lecteur HiBy : **System > Firmware update > Via SD card**. Confirmez,
   puis n'y touchez plus jusqu'au démarrage de GabagoolOS.
5. Si `r1.upt` est encore sur la carte ensuite, supprimez-le.

## À la main, avec le zip

Pour une carte qui contient déjà GabagoolOS, ou si vous voulez voir ce qui est
copié sur votre carte.

Une dizaine de minutes. Il vous faut le R1, son câble USB, un ordinateur et les
deux fichiers de la [dernière version](https://github.com/SmallGaps/gabagoolOS/releases/latest) :

- `GabagoolOS-<version>-HiBy-R1.zip` : le lecteur. Il se trouve sur votre carte SD.
- `GabagoolOS-<version>-boot-menu.upt` : le menu de démarrage. Vous l'installez
  une seule fois avec l'outil de mise à jour de HiBy.

### 1. Mettre GabagoolOS sur la carte

Le zip contient un dossier nommé `.rockbox`. Son nom commence par un point, donc
votre ordinateur le masque. C'est l'étape qu'on rate le plus souvent.

1. Décompressez le zip. Vous verrez `START HERE.txt` et, une fois les fichiers
   masqués affichés, le dossier `.rockbox`.
2. Affichez les fichiers masqués :
   - **Mac :** dans le Finder, appuyez sur Cmd + Maj + . (la touche point).
   - **Windows 11 :** Explorateur de fichiers > Affichage > Afficher > Éléments masqués.
   - **Windows 10 :** Explorateur de fichiers > Affichage > cochez Éléments masqués.
   - **Linux et Chromebook :** appuyez sur Ctrl + H dans l'app Fichiers.
3. Copiez `.rockbox` **à la racine de la carte**, pas dans un autre dossier.
   - **Une mise à jour, pas une première installation ?** Fusionnez au lieu de
     remplacer, pour garder vos réglages et vos sauvegardes. Sur Mac, maintenez
     la touche **Option** pendant que vous faites glisser `.rockbox` sur la
     carte, puis choisissez **Fusionner**. Sous Windows, choisissez **Remplacer
     les fichiers dans la destination** (Windows fusionne les dossiers).
4. Éjectez la carte sur l'ordinateur avant de débrancher le câble.

Si `.rockbox` s'est retrouvé un dossier trop bas, les menus de démarrage récents
le trouvent et le remettent d'eux-mêmes à la racine de la carte. Rien n'est
supprimé.

### 2. Installer le menu de démarrage (une seule fois)

1. Retirez tout autre fichier `.upt` de la racine de la carte.
2. Copiez `GabagoolOS-<version>-boot-menu.upt` à la racine de la carte et
   renommez-le **`r1.upt`**. L'outil de mise à jour de HiBy ne cherche que ce nom.
3. Éjectez la carte, débranchez le câble et allumez le R1.
4. Dans le lecteur HiBy : **System > Firmware update > Via SD card** (Système >
   Mise à jour du firmware > Par carte SD). Confirmez, puis n'y touchez plus
   jusqu'au redémarrage.
5. Ensuite, supprimez `r1.upt` de la carte.

C'est fait. Le R1 démarre maintenant sur GabagoolOS. Pour lancer le lecteur HiBy
à la place, ouvrez **Réglages > Système > Avancé > Menu de démarrage** dans
GabagoolOS et touchez **Redémarrer sur l'écran de choix**.

Quelle que soit la méthode, le menu de démarrage est le firmware 2.1 de HiBy
lui-même, avec un petit menu en plus. Si votre R1 était en 1.6 ou en 2.0, son
lecteur HiBy passe aussi en 2.1. C'est normal.

## Mettre à jour plus tard

Connectez-vous au Wi-Fi, puis **Réglages > Système > Mise à jour logicielle >
Rechercher des mises à jour**. Dans la version 1.6.5 et les précédentes, c'est
dans **Réglages > Mise à jour logicielle**. Le lecteur télécharge la mise à
jour, la vérifie et propose de redémarrer. Vos réglages, votre musique, vos
playlists et vos sauvegardes ne sont jamais touchés. **Version précédente**, sur
le même écran, vous ramène à la version d'avant.

## Si vous venez d'un autre firmware personnalisé

- Par Wi-Fi ou avec le fichier unique, vous n'avez rien à préparer. Si la carte
  contient un dossier `.rockbox` de Rockbox standard ou d'un firmware basé
  dessus, il est renommé en `.rockbox-old-1` et reste sur la carte.
- Avec le zip, renommez d'abord ce dossier vous-même, par exemple en
  `.rockbox-old`, pour que les deux ne se mélangent pas.
- Les firmwares qui gardent leurs fichiers dans leurs propres dossiers peuvent
  rester tels quels. Installer notre menu de démarrage remplace celui de l'autre
  firmware.

Vous pourrez supprimer les anciens dossiers plus tard si vous voulez récupérer la
place.

## Revenir au firmware d'origine

1. Copiez le fichier du firmware officiel HiBy à la racine de la carte sous le
   nom `r1.upt` (retirez d'abord tout autre `.upt`).
2. Dans GabagoolOS, ouvrez **Réglages > Système > Avancé > Menu de démarrage** et
   touchez **Redémarrer sur l'écran de choix**. Choisissez **HiBy Player**, puis
   **System > Firmware update > Via SD card**.
3. Le menu de démarrage est alors supprimé. Supprimez le dossier `.rockbox` si
   vous voulez récupérer la place. Votre musique n'est jamais touchée.

## Si votre R1 ne démarre plus

Cela peut arriver si la batterie ou la carte a lâché pendant l'installation du
menu de démarrage. Le programme d'installation écrit dans la mémoire du R1, pas
sur votre carte : votre musique ne devrait donc rien avoir.

**D'abord, laissez-lui du temps.** Une installation ressemble à un démarrage
lent et prend normalement une minute environ. Laissez le R1 en charge 20 minutes
avec la carte dedans, sans appuyer sur rien. Allumez-le ensuite comme d'habitude
et attendez 5 minutes.

**Toujours rien ?** Maintenez la touche marche 15 secondes pour éteindre le R1.
Maintenez Volume haut, appuyez sur la touche marche et gardez Volume haut
enfoncé encore 10 secondes. Attendez 5 minutes. Si le fichier du menu de
démarrage est encore sur la carte, il est réinstallé.

**Si cela ne suffit pas,** mettez un nouveau fichier sur la carte. Tant que le
R1 ne démarre pas, l'ordinateur ne peut pas voir la carte à travers lui : il
vous faut un lecteur de cartes, ou bien un ordinateur ou un téléphone avec un
emplacement pour la carte.

1. Téléchargez `GabagoolOS-<version>-boot-menu.upt` depuis la [dernière
   version](https://github.com/SmallGaps/gabagoolOS/releases/latest). Pas le
   zip, ni le fichier `.gbupdate`.
2. Maintenez la touche marche 15 secondes pour éteindre le R1. Retirez la carte
   et mettez-la dans le lecteur.
3. Copiez le fichier à la racine de la carte, pas dans un dossier, et
   renommez-le `r1.upt`. S'il y a déjà un `r1.upt`, remplacez-le. S'il y a un
   `update.upt`, déplacez-le dans un dossier.
4. Éjectez la carte et remettez-la dans le R1.
5. Maintenez Volume haut, appuyez sur la touche marche et gardez Volume haut
   enfoncé encore 10 secondes.
6. N'y touchez pas pendant 5 minutes. Le R1 installe le fichier et démarre tout
   seul.
7. Quand il fonctionne à nouveau, supprimez `r1.upt` de la racine de la carte.

**Il ne démarre toujours pas ?** Refaites les étapes 2 à 6 avec le firmware de
HiBy. Dans le [centre d'aide HiBy](https://store.hiby.com/apps/help-center),
ouvrez "HiBy R1 Firmware Download & Guidance". Choisissez **V2.1**, pas une
version plus ancienne. Le lecteur HiBy revient et notre menu de démarrage est
supprimé. GabagoolOS et votre musique restent sur la carte. Quand le lecteur
HiBy s'ouvre, laissez le R1 allumé une minute avant de l'éteindre.

Volume bas ne sert à rien ici. Cette touche ouvre notre menu de démarrage, et
c'est justement lui qui manque.

Nous avons essayé d'installer ainsi le fichier du menu de démarrage, mais
seulement sur un R1 qui marchait encore, d'avant le firmware HiBy 2.0. Nous ne
l'avons pas essayé sur un R1 qui ne démarre plus, et nous n'avons pas essayé les
fichiers V2.0 et V2.1 de HiBy.

Toujours bloqué ? Écrivez à hello@smallgapsstudio.com et dites-nous ce que
l'écran affiche.

## En cas de problème

- **« GabagoolOS isn't on this card »** (GabagoolOS n'est pas sur cette carte) :
  le R1 ne trouve pas `.rockbox` à la racine de la carte. Copiez-le à cet endroit
  (étape 1, avec les fichiers masqués affichés).
- **« GabagoolOS couldn't start »** (GabagoolOS n'a pas pu démarrer) : les
  fichiers sont là mais abîmés, souvent à cause d'une copie interrompue. Copiez
  à nouveau `.rockbox` depuis le zip et fusionnez, comme pour une mise à jour à
  l'étape 1. Sur Mac, ne choisissez pas **Remplacer** : cela supprime vos
  réglages et vos sauvegardes. Pas de bouton **Fusionner**, ou toujours pas de
  démarrage ? Renommez le `.rockbox` de la carte en `rockbox-old`, puis copiez le
  nouveau. GabagoolOS démarre comme neuf, et vos anciens réglages et sauvegardes
  restent dans `rockbox-old`.
- **Il reste sur l'image de démarrage** : un fichier de la carte est peut-être
  abîmé. Maintenez la touche marche jusqu'à ce que l'écran s'éteigne, sortez la
  carte et mettez-la dans un lecteur de cartes sur votre ordinateur. Ouvrez la
  [page d'installation](https://smallgapsstudio.com/gabagoolos/install/) dans
  Chrome ou Edge, choisissez la carte et cliquez sur le bouton. La page vérifie
  chaque fichier et remplace ceux qui sont abîmés. Vos réglages, thèmes,
  historique et playlists restent.
- **« Cannot boot Rockbox! »** : la même chose que le premier, sur un menu de
  démarrage plus ancien.
- Appuyez sur n'importe quel bouton sur ces écrans pour ouvrir le menu de
  démarrage. HiBy Player est aussi dans ce menu.
- **Pour tout le reste :** dans GabagoolOS, **Réglages > Système > Rapports de
  bug > Créer un rapport de bug**, puis envoyez-nous le fichier
  `gabagool-report-….txt`, à la racine de la carte, dans une
  [issue GitHub](https://github.com/SmallGaps/gabagoolOS/issues) ou sur
  [r/GabagoolOS](https://www.reddit.com/r/GabagoolOS/).

## Prendre soin de votre carte (Look after your card)

- Éjectez toujours la carte sur l'ordinateur avant de débrancher le câble.
- Éteignez le R1 depuis GabagoolOS (maintenez la touche marche, puis éteignez)
  plutôt que de laisser la batterie se vider.
- Si GabagoolOS affiche **« Votre carte SD a besoin d'une vérification
  rapide »**, lancez S.O.S. dans Utilitaire de disque (Mac) ou Propriétés >
  Outils > Vérifier (Windows), puis remettez la carte.

GabagoolOS est un projet de fans, ni créé ni pris en charge par HiBy. Installer
un firmware se fait à vos risques ; gardez le fichier officiel HiBy à portée de
main.
