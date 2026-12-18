-- nnn
require("nnn").setup({})
vim.g["nnn#set_default_mappings"] = false   

vim.g["nnn#layout"] = 'new'
vim.g["nnn#layout"] = { 'left', '~20%' }
vim.g["nnn#layout"] = { window = { width = 0.9, height = 0.6, highlight = "" } }   


vim.keymap.set("n", "<leader>nn", "<cmd>NnnPicker<CR>", { silent = true })
vim.keymap.set("n", "<leader>n", "<cmd>NnnPicker %:p:h<CR>", { silent = true })   

vim.keymap.set("n", "<C-e>", "<cmd>NnnPicker<CR>")

