-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(gateway, phone, public_server, remote, service)
  for _, site in ipairs({gateway, phone, remote, service, public_server}) do
    if site ~= "" then return site end
  end
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
