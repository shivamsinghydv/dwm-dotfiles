-- Keymaps are automatically loaded on the VeryLazy event
-- Default keymaps that are always set: https://github.com/LazyVim/LazyVim/blob/main/lua/lazyvim/config/keymaps.lua
-- Add any additional keymaps here
local map = vim.keymap.set

-- Run: compile with optimizations and run in a terminal split

map("n", "<leader>rr", function()
  vim.cmd("write")
  local file = vim.fn.shellescape(vim.fn.expand("%:p"))
  local out = vim.fn.shellescape(vim.fn.expand("%:p:r"))
  local input = vim.fn.getcwd() .. "/input.txt"

  local run = out
  if vim.fn.filereadable(input) == 1 then
    run = run .. " < " .. vim.fn.shellescape(input)
  end

  vim.cmd("botright 12split")
  vim.cmd(string.format("terminal g++ -std=c++17 -g -O0 -DLOCAL -Wall %s -o %s && %s", file, out, run))
  vim.cmd("startinsert")
end, { desc = "Compile & run" })

-- Debug: compile with -g -O0, then launch under codelldb via nvim-dap
map("n", "<leader>rd", function()
  vim.cmd("write")
  local file = vim.fn.expand("%:p")
  local out = vim.fn.expand("%:p:r") .. "_debug"
  local res = vim.system({ "g++", "-std=c++17", "-g", "-O0", file, "-o", out }):wait()
  if res.code ~= 0 then
    vim.notify(res.stderr, vim.log.levels.ERROR)
    return
  end
  require("dap").run({
    type = "codelldb",
    request = "launch",
    name = "Debug current file",
    program = out,
    cwd = vim.fn.expand("%:p:h"),
    stdio = { "input.txt, nil, nil" },
    -- stdio = { "input.txt", nil, nil }, -- uncomment to feed stdin from a file
  })
end, { desc = "Compile & debug" })
