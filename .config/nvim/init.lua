-- core
require('core.keybinds')
require('core.plugins')
require('core.compeletion')

-- plugins
require('plugins.telescope')
require('plugins.nnn')
require('plugins.treesitter')
require('plugins.lsp')

-- themeing
require("gruvbox").setup()
vim.cmd.colorscheme("gruvbox")
vim.opt.guicursor = ('a:hor20')


