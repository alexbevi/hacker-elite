-- SPDX-License-Identifier: GPL-3.0-or-later

local pages = {
  ["internic.directory"] = "directory",
  ["links.list"] = "links",
  ["stocks.browse"] = "quotes",
  ["console.open"] = "console",
  ["files.list"] = "files",
  ["bank.statement.read"] = "statement",
  ["logs.read"] = "logs",
  ["records.read"] = "records",
}

local native_children = {directory = true, links = true, quotes = true, console = true}

local function handle(source)
  local page = pages[source] or "view"
  host.command(page, native_children[page] and "native-child" or "")
  return source
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
