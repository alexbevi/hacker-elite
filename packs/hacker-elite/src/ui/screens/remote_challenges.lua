-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = (...).remote
local children = { password = true, cypher = true, voice = true }
local catalog = { ["lan-main-server"] = "mainframe", ["lan-authentication"] = "criminal" }

local function title(site, name)
  if site == "lan-main-server" then return remote.prefix .. "lan-main-server.high-security.title" end
  return remote.title(site, name)
end

local function status_images(prefix)
  local images = {}
  for _, key in ipairs({"granted", "denied"}) do
    if not host.measured(prefix .. key) then
      images[key] = "access" .. key .. ".tif"
      host.preload_image(images[key])
    end
  end
  return images
end

local function indicator(id, key, image, y, action, tip)
  if image then
    host.image(id, image, image, image, 335, y, 100, 20, 100, action, tip)
    host.image_label(key)
  else
    host.text(id, key, "center", 335, y, 100, 20, action, tip)
  end
end

local function row(index, kind, granted, label, prefix, images)
  local y = 140 + (index - 1) * 40
  local suffix = " " .. (index - 1)
  local tip = prefix .. "system.tooltip"
  local shade = granted and 0 or 51
  local blue = granted and 77 or 179
  for _, offset in ipairs({9, 14}) do
    host.underlay(30, y + offset, 300, 2, shade, shade, blue)
  end
  host.text("highsecurity_systemtitle" .. suffix, label, granted and "dimmed-option" or "option",
            40, y - 2, 290, 25, kind, tip)
  host.hit_box(30, y, 300, 25)
  local key = granted and "granted" or "denied"
  indicator("highsecurity_systemstatus" .. suffix, prefix .. key, images[key], y, kind, tip)
end

local function open()
  return "challenges"
end

local function handle(state, action)
  if children[action] then
    host.command("challenge", action)
  elseif action == "proceed" then
    host.command("proceed", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, ...)
  local base = remote.prefix .. (catalog[site] or site) .. "."
  local prefix = base .. "high-security."
  host.text("highsecurity_maintitle", title(site, name), "title", 80, 60, 350, 25, "", "")
  host.text("highsecurity_subtitle", prefix .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
  local images = status_images(prefix)
  for index = 1, count do
    local kind, granted = select(2 * index - 1, ...)
    local label = prefix .. kind
    if site == "lan-main-server" and kind == "voice" then
      label = remote.prefix .. "lan-main-server.high-security.voice"
    end
    row(index, kind, granted, label, prefix, images)
  end
  local label = base .. "proceed"
  remote.proceed("highsecurity_proceed", label, 335, 350, "proceed", host.measured(label))
  return "form"
end

return { open = open, handle = handle, compose = compose }
