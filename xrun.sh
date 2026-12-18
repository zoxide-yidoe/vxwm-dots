#!/bin/fish

set -gx TERM xterm-256color
set -gx TERMINAL alacritty
set -gx BROWSER chromium

pipewire &

exec xinit
