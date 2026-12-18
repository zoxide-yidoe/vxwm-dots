local capabilities = require('cmp_nvim_lsp').default_capabilities()

vim.lsp.config('rust_analyzer', {
  capabilities = capabilities,
})

vim.lsp.config('pyright', {
  capabilities = capabilities,
})

vim.lsp.config('lua_ls', {
  capabilities = capabilities,
  settings = {
    Lua = {
      runtime = { version = 'LuaJIT' },
    },
  },
})

vim.lsp.enable({ 'rust_analyzer', 'pyright', 'lua_ls' })   
