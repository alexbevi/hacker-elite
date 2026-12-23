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

return { title = title, prefix = prefix, bank = bank }
