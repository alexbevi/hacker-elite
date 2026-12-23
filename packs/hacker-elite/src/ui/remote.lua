-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:remote."
local bank = "hacker-elite:public-service.bank."

local function title(site, name)
  if site == "company" or site == "mainframe" or site == "files" or site == "bank" then
    host.string_arg("company", name)
    return host.format(site == "bank" and bank .. "title" or prefix .. "company.title")
  end
  if site == "academic" or site == "criminal" then
    host.string_arg("computer", name)
    return host.format(prefix .. site .. ".title")
  end
  return prefix .. (site == "test" and "internal" or site) .. ".title"
end

local function security_heading(site, name)
  if site == "lan-main-server" then
    return prefix .. "lan-main-server.high-security.title", prefix .. "mainframe."
  end
  local catalog = site == "lan-authentication" and "criminal" or site
  return title(site, name), prefix .. catalog .. "."
end

local function proceed(id, label, x, y, action, measured)
  local tip = label .. ".tooltip"
  if measured then
    host.text(id, label, "button", x, y, 80, 15, action, tip)
  else
    host.image(id, "proceed.tif", "proceed_h.tif", "proceed_c.tif",
               x, y, 80, 15, 100, action, tip)
    host.image_label(label)
  end
end

return {
  title = title,
  security_heading = security_heading,
  proceed = proceed,
  prefix = prefix,
  bank = bank,
}
