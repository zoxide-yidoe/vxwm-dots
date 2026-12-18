#!/bin/sh

if [ -z "$DBUS_SESSION_BUS_ADDRESS" ]; then
  eval "$(dbus-launch --sh-syntax --exit-with-session --exit-with-x11)"
fi

export XDG_CURRENT_DESKTOP=vxwm
export XDG_SESSION_TYPE=x11

dbus-update-activation-environment --all

xbacklight -set 10 &
feh --bg-fill ~/Pictures/wall/sta-wall/gruvbox/wall2.png
xset r rate 200 50 &
xinput set-prop 7 322 0 1 0
xinput set-prop 7 319 -0.34
picom &

while type vxwm >/dev/null; do vxwm && continue || break; done
