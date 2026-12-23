-- SPDX-License-Identifier: GPL-3.0-or-later
local remote, menu = (...).remote, (...).menu
local operations = {
  news = "news.read",
  missions = "missions.list",
  software = "software.purchase",
  hardware = "hardware.purchase",
  gateway = "gateway.exchange",
  rankings = "rankings.read",
  help = "help.read",
  admin = "host.admin",
  versions = "campaign.versions.read",
  files = "files.list",
  logs = "logs.read",
  console = "console.open",
  records = "records.read",
  links = "links.list",
  security = "host.admin",
  quotes = "stocks.browse",
}

local function option(name, page)
  return {name = name, page = page}
end

local records = {option("records", 5), option("logs", 4)}
local server = {option("files", 4), option("logs", 5), option("console", 6)}
local menus = {
  internal = {
    option("news", 11), option("missions", 4), option("software", 6),
    option("hardware", 7), option("gateway", 8), option("rankings", 12),
    option("help", 20), option("admin", 13),
  },
  test = {option("files", 4), option("logs", 3), option("console", 5)},
  company = {option("files", 2), option("records", 4), option("links", 6), option("admin", 7)},
  mainframe = server,
  ["lan-main-server"] = server,
  academic = records,
  ["social-security"] = records,
  criminal = {option("records", 7), option("logs", 6), option("security", 9)},
  ["stock-market"] = {option("quotes", 7), option("admin", 8)},
}
local administration = {
  internal = {option("files", 14), option("security", 9), option("logs", 10), option("exit", 1)},
  company = {option("logs", 3), option("security", 5), option("console", 8), option("exit", 1)},
  ["stock-market"] = {option("logs", 10), option("exit", 5)},
}
local no_tips = {test = true, academic = true, ["social-security"] = true, criminal = true}

local function keys(site, prefix, name)
  local key = prefix .. name
  if site == "lan-main-server" then
    if name == "console" then key = remote.prefix .. "mainframe.menu.console" end
    if name == "files" then return key .. ".label", remote.prefix .. "mainframe.menu.files.tooltip" end
  end
  return key .. ".label", no_tips[site] and "" or key .. ".tooltip"
end

local function menu_rows(options, reports, site, prefix)
  local rows = {}
  local capacity = 22
  local function add(item, index, suffix)
    local name = item.name
    local label, tip = keys(site, prefix, name)
    local enabled = name == "exit" or host.permitted(operations[name])
    rows[#rows + 1] = {index = index, page = item.page, suffix = suffix, label = label,
                       tip = tip, action = enabled and name or ""}
  end

  for index, item in ipairs(options) do
    if item.name == "rankings" then
      for copy = 1, math.min(reports, capacity - #rows) do
        local suffix = copy == 1 and "" or " " .. (copy - 1)
        add(option("versions", 3), #options, suffix)
      end
    end
    if #rows == capacity then break end
    add(item, index - 1)
  end
  return rows
end

local function open()
  return "menu"
end

local function handle(state, action)
  if action == "exit" then
    host.command("close", "")
  elseif operations[action] then
    host.command("select", operations[action])
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, admin, company, reports)
  local prefix = remote.prefix .. site .. (admin and ".admin." or ".menu.")
  local rows = menu_rows((admin and administration or menus)[site], reports, site, prefix)
  menu.draw(address, remote.title(site, company), prefix .. "subtitle", rows)
  return "form"
end

return { open = open, handle = handle, compose = compose }
