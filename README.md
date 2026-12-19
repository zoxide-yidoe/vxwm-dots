# vxwm-dots
ITs a complete of my of vxwm dot files nothing useless productive config i will some more in the future
btw i somethings that will you need

-- 1. Build tools

```bash
doas xbps-install -S \
    base-devel git cmake meson ninja pkg-config \
    make gcc gcc-c++ clang \
    ninja \
    rust cargo go
```
-- 2. X11 and window manager development libraries

-- These cover common dependencies for custom X11 window managers, compositors and utilities.

```bash
doas xbps-install -S \
libX11-devel libXft-devel libXinerama-devel \
libXrandr-devel libXrender-devel libXext-devel \
libXfixes-devel libXcomposite-devel libXdamage-devel \
libXcursor-devel libXres-devel libXss-devel \
libxcb-devel xcb-util-devel xcb-util-wm-devel \
xcb-util-image-devel xcb-util-keysyms-devel \
xcb-util-renderutil-devel xcb-util-xrm-devel \
libconfig-devel libev-devel pixman-devel \
libGL-devel libepoxy-devel
```

-- 3. command build packages for cava,ueberzug

```bash
sudo xbps-install -S \
fftw-devel ncurses-devel \
alsa-lib-devel libpulseaudio-devel \
pipewire-devel \
libass-devel libdrm-devel \
libva-devel libvdpau-devel \
libXv-devel libplacebo-devel \
libjpeg-turbo-devel libpng-devel
```

-- These cover common audio visualizer and media-library development requirements. Individual projects may need additional dependencies depending on their build options.

-- 4. Your desktop applications

```bash
doas xbps-install -S \
picom neovim fish \
mpv mpd \
cava \
nnn \
alsa-utils \
xorg-server xinit \
xrandr xset xsetroot \
xinput xprop xwininfo \
xdotool xclip xsel \
xdg-utils xdg-user-dirs \
dbus
```

--- You can build your own dmenu and VXWM rather than installing the repository versions.

--- 5. Terminal and desktop integration

```bash
doas xbps-install -S \ \
fontconfig-devel \
xdg-desktop-portal \
xdg-desktop-portal-gtk \
xdg-desktop-portal-termfilechooser \
```


-- For MPD's terminal interface:
```bash
doas xbps-install -S rmpc
```

you'll need build vxwm,cava,ueberzugpp,dmenu

and for terminal i use alacritty fork 
also you'll have to compile all of it

[alacritty smooth cursor](https://github.com/GregTheMadMonk/alacritty-smooth-cursor),

you'll also need to compile if not up-to-date
https://github.com/ueber-devel/ueberzug
