vim.pack.add({
  "https://github.com/jtprogru/pack-ui.nvim",
  "https://github.com/ellisonleao/gruvbox.nvim",
  "https://github.com/windwp/nvim-autopairs",
  "https://github.com/neovim/nvim-lspconfig",
  "https://github.com/rafamadriz/friendly-snippets",
  "https://github.com/nvim-lua/plenary.nvim",
  "https://github.com/nvim-telescope/telescope.nvim",
  "https://github.com/nvim-treesitter/nvim-treesitter",
  "https://github.com/mcchrish/nnn.vim",
  "https://github.com/hrsh7th/nvim-cmp",
  "https://github.com/hrsh7th/cmp-nvim-lsp",
  "https://github.com/hrsh7th/cmp-buffer",
  "https://github.com/hrsh7th/cmp-path",
  "https://github.com/L3MON4D3/LuaSnip",
  "https://github.com/saadparwaiz1/cmp_luasnip"
})


require('nvim-autopairs').setup()

-- treesitter
require('nvim-treesitter').setup()
require('nvim-treesitter').install {'lua','python','rust'}
