-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = "hacker-elite:remote."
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

local function title(site, company)
  if site == "company" or site == "mainframe" then
    host.string_arg("company", company)
    return host.format(remote .. "company.title")
  end
  if site == "academic" or site == "criminal" then
    host.string_arg("computer", company)
    return host.format(remote .. site .. ".title")
  end
  return remote .. (site == "test" and "internal" or site) .. ".title"
end

local function keys(site, prefix, name)
  local key = prefix .. name
  if site == "lan-main-server" then
    if name == "console" then key = remote .. "mainframe.menu.console" end
    if name == "files" then return key .. ".label", remote .. "mainframe.menu.files.tooltip" end
  end
  return key .. ".label", no_tips[site] and "" or key .. ".tooltip"
end

local function menu_rows(options, reports)
  local rows = {}
  local capacity = 22
  for index, item in ipairs(options) do
    if item.name == "rankings" then
      for copy = 1, math.min(reports, capacity - #rows) do
        local suffix = copy == 1 and "" or " " .. (copy - 1)
        rows[#rows + 1] = {option = option("versions", 3), index = #options, suffix = suffix}
      end
    end
    if #rows == capacity then break end
    rows[#rows + 1] = {option = item, index = index - 1, suffix = ""}
  end
  return rows
end

local function draw_row(row, address, site, prefix, offset, duration)
  local name = row.option.name
  local suffix = string.format(" %d %d %s", row.index, row.option.page, address) .. row.suffix
  local label, tip = keys(site, prefix, name)
  local enabled = name == "exit" or host.permitted(operations[name])
  local action = enabled and name or ""
  local normal = "menuscreenoption.tif"
  host.image("menuscreenimage" .. suffix, normal, enabled and "menuscreenoption_h.tif" or normal,
    enabled and "menuscreenoption_c.tif" or normal, 100, 130 + offset, 16, 16, enabled and 85 or 50, action, tip)
  host.slide(-350, 120 + offset, duration)
  host.text("menuscreentext" .. suffix, label, enabled and "option" or "dimmed-option",
    140, 125 + offset, 300, 32, action, tip)
  host.slide(-300, 115 + offset, duration)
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
  local prefix = remote .. site .. (admin and ".admin." or ".menu.")
  host.text("menuscreen_maintitle", title(site, company), "title", 80, 60, 350, 25, "", "")
  host.text("menuscreen_subtitle", prefix .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")

  local rows = menu_rows((admin and administration or menus)[site], reports)
  assert(#rows > 0, "A remote menu requires at least one option")
  local pitch = math.min(30, (768 - 125 - 32) // math.max(1, #rows - 1))
  local interval = 1000 // #rows
  for i, row in ipairs(rows) do
    draw_row(row, address, site, prefix, (i - 1) * pitch, i * interval)
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
