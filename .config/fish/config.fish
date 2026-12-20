--❯ cat ~/.config/fish/fish_variables
# This file contains fish universal variable definitions.
# VERSION: 3.0
SETUVAR --export BROWSER:firefox
SETUVAR --export TERMINAL:st
SETUVAR _fisher_jorgebucaran_2F_fisher_files:\x7e/\x2econfig/fish/functions/fisher\x2efish\x1e\x7e/\x2econfig/fish/completions/fisher\x2efish
SETUVAR _fisher_jorgebucaran_2F_hydro_files:\x7e/\x2econfig/fish/functions/fish_mode_prompt\x2efish\x1e\x7e/\x2econfig/fish/functions/fish_prompt\x2efish\x1e\x7e/\x2econfig/fish/conf\x2ed/hydro\x2efish
SETUVAR _fisher_plugins:jorgebucaran/fisher\x1ejorgebucaran/hydro
SETUVAR _fisher_upgraded_to_4_4:\x1d
SETUVAR _hydro_git_2570:main\x20\u21932\x20
SETUVAR fish_user_paths:/home/zoxide/\x2elocal/bin\x1e/home/zoxide/tools/local\x2dllms/llama\x2db12606\x1e/home/zoxide/run\x1e/opt\x1e/home/zoxide/\x2elocal/share/keyrings\x1e/home/zoxide/\x2elocal/lib\x1e/home/zoxide/\x2elocal/share
~
--❯ cat ~/.config/fish/config.fish
if status is-interactive
    set -g fish_greeting
    if test -x /usr/local/bin/neofetch
        /usr/local/bin/neofetch
    end
end
# ENV
set -gx EDITOR nvim
set -gx BROWSER chromium
set -gx kitty alacritty
set -gx XCURSOR_THEME Bibata-Modern-Classic
set -gx XCURSOR_SIZE 24
set -gx HOMEBREW_NO_AUTO_UPDATE 1

set -gx XDG_DATA_HOME "$HOME/.local/share"
set -gx --path XDG_DATA_DIRS "$XDG_DATA_HOME/flatpak/exports/share" /var/lib/flatpak/exports/share /usr/local/share /usr/share

# NNN config
set -gx NNN_USE_EDITOR 1

set -gx NNN_COLORS '4444'
set -gx NNN_FCOLORS '000042030000420300000000'


function n --wraps nnn --description 'support nnn quit and change directory'
  # Block nesting of nnn in subshells
  if test -n "$NNNLVL" -a "$NNNLVL" -ge 1
    echo "nnn is already running"
    return
  end

  # cd on every quit (exported so nnn sees it)
  if test -n "$XDG_CONFIG_HOME"
    set -x NNN_TMPFILE "$XDG_CONFIG_HOME/nnn/.lastd"
  else
    set -x NNN_TMPFILE "$HOME/.config/nnn/.lastd"
  end

  command nnn $argv

  if test -e $NNN_TMPFILE
    source $NNN_TMPFILE
    rm -- $NNN_TMPFILE
  end
end



# Hyrdro Config
set -g hydro_symbol_prompt "--❯"
set -g hydro_multiline true # put prompt symbol on a separate line
set -g hydro_fetch true # fetch git remotes in the background
set -g hydro_cmd_duration_threshold 500 # show duration when > 500ms (default: 1000)
set -g fish_prompt_pwd_dir_length 2 # chars per path segment (0 = basename only)
set -g hydro_ignored_git_paths /path/to/repo # hide git info in specific dirs

set -g hydro_color_pwd blue
set -g hydro_color_git green
set -g hydro_color_start cyan
set -g hydro_color_error red
set -g hydro_color_prompt green
set -g hydro_color_duration yellow

# ----------------------------- #
fish_add_path /home/zoxide/.local/share/
fish_add_path /home/zoxide/.local/lib/
fish_add_path /home/zoxide/run/
fish_add_path /home/zoxide/.local/bin/

# ALIAS
alias nv "$EDITOR"
alias vi "$EDITOR"
alias v "$EDITOR"
alias doas "doas "

if not test -r ~/.cache/fish/brew_init.fish
    ~/.homebrew/bin/brew shellenv fish >~/.cache/fish/brew_init.fish
end
source ~/.cache/fish/brew_init.fish
