-- SPDX-License-Identifier: GPL-3.0-or-later
local remote, menu = (...).remote, (...).menu
local menus = (...).remote_menus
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

local versions = {name = "versions", page = 3}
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
        add(versions, #options, suffix)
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
  local route = site .. (admin and ".admin" or ".menu")
  local prefix = remote.prefix .. route .. "."
  local rows = menu_rows(assert(menus[route]), reports, site, prefix)
  menu.draw(address, remote.title(site, company), prefix .. "subtitle", rows)
  return "form"
end

return { open = open, handle = handle, compose = compose }
